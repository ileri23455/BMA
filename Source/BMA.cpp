#include "BMA.h"
#include "GrandAssets.h"
#include <cmath>

namespace bma
{
namespace
{
constexpr int tableSize = 1024;
constexpr int bandCount = 11;
enum Wave { sine, saw, pulse, pianoBody, pianoHammer, reed, organ, waveCount };

struct Tables
{
    std::array<std::array<std::array<float, tableSize + 1>, bandCount>, waveCount> data {};
    Tables()
    {
        constexpr float piano[] { .78f, .29f, .21f, .14f, .11f, .095f, .065f, .048f };
        constexpr float drawbars[] { .7f, .55f, .30f, .18f, .10f, .09f, .03f, .14f };
        for (int band = 0; band < bandCount; ++band)
        {
            const int harmonics = juce::jlimit(1, 48, 24000 / (18 << band));
            for (int h = 1; h <= harmonics; ++h)
            {
                const float amplitude[waveCount] {
                    h == 1 ? 1.f : 0.f,
                    (h % 2 == 0 ? -.66f : .66f) / h,
                    .72f * std::sin(.36f * juce::MathConstants<float>::pi * h) / h,
                    h <= 8 ? piano[h - 1] : .20f / h,
                    h == 1 ? .1f : .55f / std::sqrt(static_cast<float>(h)),
                    h % 2 == 0 ? .19f / h : .85f / h,
                    h <= 8 ? drawbars[h - 1] : 0.f
                };
                for (int i = 0; i <= tableSize; ++i)
                {
                    const auto value = std::sin(juce::MathConstants<float>::twoPi * h * i / tableSize);
                    for (int wave = 0; wave < waveCount; ++wave)
                        data[wave][band][i] += amplitude[wave] * value;
                }
            }
        }
    }

    float read(Wave wave, int band, float phase) const noexcept
    {
        const auto position = (phase - std::floor(phase)) * tableSize;
        const int i = static_cast<int>(position);
        const auto& table = data[wave][band];
        return table[i] + (table[i + 1] - table[i]) * (position - i);
    }
};

struct Recording
{
    juce::AudioBuffer<float> audio;
    double rate = 44100;
    int root = 60;
};

constexpr int grandRoots[] { 21, 24, 30, 36, 42, 48, 54, 60, 66, 72, 78, 84, 90, 96, 102, 108 };
constexpr int grandVelocities[] { 3, 7, 11, 15 };

class GrandBank
{
public:
    GrandBank()
    {
        juce::OggVorbisAudioFormat format;
        for (size_t key = 0; key < std::size(grandRoots); ++key)
        {
            for (size_t velocity = 0; velocity < std::size(grandVelocities); ++velocity)
            {
                const auto name = "n" + juce::String(grandRoots[key]) + "v" + juce::String(grandVelocities[velocity]) + "_ogg";
                int length = 0;
                const auto* data = GrandAssets::getNamedResource(name.toRawUTF8(), length);
                if (data == nullptr)
                    continue;

                std::unique_ptr<juce::AudioFormatReader> reader(
                    format.createReaderFor(new juce::MemoryInputStream(data, static_cast<size_t>(length), false), true));
                if (reader == nullptr)
                    continue;

                auto& slot = takes[key][velocity];
                slot.root = grandRoots[key];
                slot.rate = reader->sampleRate;
                slot.audio.setSize(2, static_cast<int>(reader->lengthInSamples));
                if (!reader->read(&slot.audio, 0, slot.audio.getNumSamples(), 0, true, true))
                    slot.audio.setSize(0, 0);
            }
        }
    }

    const Recording* choose(int note, float velocity) const noexcept
    {
        if (note < 21 || note > 108)
            return nullptr;

        size_t closest = 0;
        for (size_t key = 1; key < std::size(grandRoots); ++key)
            if (std::abs(note - grandRoots[key]) < std::abs(note - grandRoots[closest]))
                closest = key;

        const auto zone = velocity < .30f ? 0 : velocity < .54f ? 1 : velocity < .77f ? 2 : 3;
        const auto& take = takes[closest][static_cast<size_t>(zone)];
        return take.audio.getNumSamples() > 1 ? &take : nullptr;
    }

private:
    std::array<std::array<Recording, std::size(grandVelocities)>, std::size(grandRoots)> takes;
};

const GrandBank& grandBank()
{
    static const GrandBank bank;
    return bank;
}

struct FactorySound final : juce::SynthesiserSound
{
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

struct SampleSound final : juce::SynthesiserSound
{
    Recording recording;
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class Engine final : public juce::Synthesiser
{
public:
    void replaceSound(juce::SynthesiserSound* source)
    {
        const juce::ScopedLock guard(lock);
        allNotesOff(0, false);
        clearSounds();
        addSound(source);
    }
};

struct Voice final : juce::SynthesiserVoice
{
    Voice(const Tables& waveTables, const GrandBank& grand, std::atomic<float>& selection, std::atomic<float>& shift)
        : tables(waveTables), piano(grand), patchIndex(selection), octave(shift) {}
    bool canPlaySound(juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<FactorySound*>(sound) != nullptr || dynamic_cast<SampleSound*>(sound) != nullptr;
    }

    void startNote(int note, float velocity, juce::SynthesiserSound* sound, int wheel) override
    {
        note = juce::jlimit(0, 127, note + 12 * static_cast<int>(octave.load()));
        patch = &patches[static_cast<int>(patchIndex.load())];
        const auto* imported = dynamic_cast<SampleSound*>(sound);
        factoryGrand = imported == nullptr && patch->tone == Tone::piano;
        const auto playingVelocity = juce::jlimit(0.f, 1.f, velocity + (patch->colour - .67f) * .28f);
        sample = imported != nullptr ? &imported->recording : factoryGrand ? piano.choose(note, playingVelocity) : nullptr;
        factoryGrand = factoryGrand && sample != nullptr;
        filteredL = filteredR = 0.f;
        const auto cutoff = patch->colour < .3f ? 2100.f + velocity * 1900.f : 13500.f + velocity * 2500.f;
        sampleFilter = 1.f - std::exp(-juce::MathConstants<float>::twoPi * cutoff / static_cast<float>(getSampleRate()));
        hz = static_cast<float>(juce::MidiMessage::getMidiNoteInHertz(note));
        strength = velocity * (.30f + .70f * velocity);
        if (factoryGrand)
            strength = .55f + .55f * velocity;
        touch = velocity;
        phase = phaseB = phaseC = upper = 0.f;
        lfo = (note % 13) / 13.f;
        elapsed = 0.f;
        samplePos = 0.0;
        sampleRatio = sample != nullptr ? sample->rate / getSampleRate() * std::exp2((note - sample->root) / 12.0) : 0.0;
        band = juce::jlimit(0, bandCount - 1, static_cast<int>(std::ceil(std::log2(hz * 1.16f / 18.f * 48000.f / static_cast<float>(getSampleRate())))));
        env.reset();
        env.setSampleRate(getSampleRate());
        env.setParameters(sample != nullptr
            ? juce::ADSR::Parameters { .002f, .20f, 1.f, factoryGrand ? patch->release : .42f }
            : juce::ADSR::Parameters { patch->attack, patch->decay, patch->sustain, patch->release });
        pitchWheelMoved(wheel);
        env.noteOn();
    }

    void stopNote(float, bool allowTail) override
    {
        if (allowTail)
            env.noteOff();
        else
            finish();
    }

    void pitchWheelMoved(int position) override
    {
        bend = std::exp2((position - 8192) / 49152.f);
    }

    void controllerMoved(int, int) override {}

    void renderNextBlock(juce::AudioBuffer<float>& out, int start, int count) override
    {
        if (!isVoiceActive())
            return;

        const auto invRate = static_cast<float>(1.0 / getSampleRate());
        const auto step = hz * bend * invRate;
        const auto colour = patch->colour;
        const auto motion = patch->motion;
        const auto detune = 1.002f + .012f * motion;
        auto* left = out.getWritePointer(0, start);
        auto* right = out.getWritePointer(1, start);
        for (int i = 0; i < count; ++i)
        {
            const float amplitude = env.getNextSample() * strength * .44f;
            if (!env.isActive())
            {
                finish();
                break;
            }

            float l = 0.f, r = 0.f;
            if (sample != nullptr)
            {
                const int index = static_cast<int>(samplePos);
                if (index >= sample->audio.getNumSamples() - 1)
                {
                    finish();
                    break;
                }
                const auto fraction = static_cast<float>(samplePos - index);
                const auto* sl = sample->audio.getReadPointer(0, index);
                const auto* sr = sample->audio.getReadPointer(sample->audio.getNumChannels() - 1, index);
                l = sl[0] + (sl[1] - sl[0]) * fraction;
                r = sr[0] + (sr[1] - sr[0]) * fraction;
                if (factoryGrand)
                {
                    filteredL += sampleFilter * (l - filteredL);
                    filteredR += sampleFilter * (r - filteredR);
                    l = filteredL * 3.2f;
                    r = filteredR * 3.2f;
                }
                samplePos += sampleRatio * bend;
            }
            else
            {
                const auto osc = [this](Wave wave, float p) { return tables.read(wave, band, p); };
                const auto vibrato = osc(sine, lfo);
                const auto fundamental = osc(sine, phase);
                switch (patch->tone)
                {
                    case Tone::piano:
                    {
                        const auto strike = std::exp(-elapsed * (7.f + .008f * hz)) * colour * touch;
                        const auto body = osc(pianoBody, phase) * .71f + fundamental * .18f;
                        l = body + .11f * osc(pianoBody, phaseB) + strike * osc(pianoHammer, phaseC) * .28f;
                        r = body + .11f * osc(pianoBody, phaseC) + strike * osc(pianoHammer, phaseB) * .28f;
                        break;
                    }
                    case Tone::tine:
                    {
                        const auto bell = (.07f + .25f * colour * touch) * std::exp(-elapsed * (1.3f + colour));
                        const auto core = osc(sine, phase + bell * osc(sine, phase * 3.f));
                        const auto tremolo = vibrato * motion * .28f;
                        l = core * (.78f + tremolo) + .13f * osc(sine, phaseB);
                        r = core * (.78f - tremolo) + .13f * osc(sine, phaseC);
                        break;
                    }
                    case Tone::reed:
                        l = r = (.64f * fundamental + .42f * colour * touch * osc(reed, phase)) * (.86f + .12f * vibrato);
                        break;
                    case Tone::pad:
                    case Tone::strings:
                    {
                        const auto wave = patch->tone == Tone::strings ? saw : pulse;
                        const auto centre = fundamental * (1.f - colour) * .56f + osc(saw, phase) * colour * .36f;
                        const auto shimmer = .042f * motion * osc(sine, 2.f * lfo);
                        l = centre + osc(wave, phaseB + shimmer) * (.44f + .12f * vibrato);
                        r = centre + osc(wave, phaseC - shimmer) * (.44f - .12f * vibrato);
                        break;
                    }
                    case Tone::synth:
                    {
                        const auto bite = (.14f + colour * .68f * touch) * (.56f + .44f * std::exp(-elapsed * 5.f));
                        l = .54f * fundamental + bite * (.64f * osc(saw, phase) + .36f * osc(pulse, phaseB));
                        r = .54f * fundamental + bite * (.64f * osc(saw, phase) + .36f * osc(pulse, phaseC));
                        break;
                    }
                    case Tone::organ:
                    {
                        const auto core = osc(organ, phase) * .68f;
                        l = core * (.87f + .12f * vibrato) + .09f * osc(organ, phaseB);
                        r = core * (.87f - .12f * vibrato) + .09f * osc(organ, phaseC);
                        break;
                    }
                    case Tone::bell:
                    {
                        const auto strike = (.09f + touch * .29f) * colour * std::exp(-elapsed * (3.f + 5.f * colour));
                        const auto partial = .36f * colour * std::exp(-elapsed * (1.3f + motion));
                        const auto core = osc(sine, phase + strike * osc(sine, upper));
                        const auto octaveTone = .15f * osc(sine, phase * 2.f) * std::exp(-elapsed * 2.f);
                        l = .58f * core + octaveTone + partial * (.72f * osc(sine, phaseB) + .28f * osc(sine, phaseC));
                        r = .58f * core + octaveTone + partial * (.28f * osc(sine, phaseB) + .72f * osc(sine, phaseC));
                        break;
                    }
                    case Tone::bass:
                        l = r = fundamental * .77f + osc(saw, phase) * .26f + .09f * osc(sine, phase * 2.f);
                        break;
                }
                const float vibratoDepth = patch->tone == Tone::strings ? .004f : .0006f * motion;
                advance(phase, step * (1.f + vibratoDepth * vibrato));
                if (patch->tone == Tone::bell)
                {
                    advance(phaseB, step * (2.01f + .38f * motion));
                    advance(phaseC, step * (2.74f + .91f * colour));
                    advance(upper, step * (3.4f + .73f * motion));
                }
                else
                {
                    advance(phaseB, step * detune);
                    advance(phaseC, step / detune);
                }
                const auto movement = patch->tone == Tone::pad ? .13f + motion * .75f : 2.8f + motion * 5.f;
                advance(lfo, movement * invRate);
                elapsed += invRate;
            }

            left[i] += l * amplitude;
            right[i] += r * amplitude;
        }
    }

private:
    void finish()
    {
        env.reset();
        sample = nullptr;
        clearCurrentNote();
    }

    static void advance(float& phaseValue, float step)
    {
        phaseValue += step;
        phaseValue -= std::floor(phaseValue);
    }

    const Tables& tables;
    const GrandBank& piano;
    std::atomic<float>& patchIndex;
    std::atomic<float>& octave;
    const Patch* patch = nullptr;
    const Recording* sample = nullptr;
    bool factoryGrand = false;
    float filteredL = 0.f, filteredR = 0.f, sampleFilter = 1.f;
    juce::ADSR env;
    float hz = 0.f, strength = 0.f, touch = 0.f, bend = 1.f, elapsed = 0.f;
    float phase = 0.f, phaseB = 0.f, phaseC = 0.f, upper = 0.f, lfo = 0.f;
    double samplePos = 0.0, sampleRatio = 0.0;
    int band = 0;
};

const Tables& tables()
{
    static const Tables shared;
    return shared;
}

struct Mix { int patch; float level; float pan; };
constexpr Mix performances[][4] {
    { { 0, .74f, 0.f }, { 7, .36f, 0.f }, { -1, 0, 0 }, { -1, 0, 0 } },
    { { 3, .72f, -.10f }, { 8, .37f, .16f }, { -1, 0, 0 }, { -1, 0, 0 } },
    { { 1, .68f, 0.f }, { 9, .31f, -.16f }, { 14, .29f, .18f }, { -1, 0, 0 } },
    { { 6, .59f, 0.f }, { 12, .39f, -.17f }, { 13, .32f, .19f }, { 16, .21f, 0.f } },
    { { 2, .70f, 0.f }, { 15, .43f, .05f }, { -1, 0, 0 }, { -1, 0, 0 } },
    { { 4, .67f, -.05f }, { 17, .36f, .14f }, { 11, .33f, -.10f }, { -1, 0, 0 } },
    { { 22, .72f, .08f }, { 0, .45f, -.10f }, { 27, .38f, 0.f }, { -1, 0, 0 } },
    { { 25, .65f, .13f }, { 12, .43f, -.22f }, { 14, .28f, .08f }, { -1, 0, 0 } }
};
constexpr int defaultPatches[] { 0, 7, 3, 14, 8, 17, 15, 20 };
}

struct Processor::Layer
{
    Layer(juce::AudioProcessorValueTreeState& params, int n)
        : on(params.getRawParameterValue(layerID(n, "on"))),
          patch(params.getRawParameterValue(layerID(n, "patch"))),
          level(params.getRawParameterValue(layerID(n, "level"))),
          pan(params.getRawParameterValue(layerID(n, "pan"))),
          tone(params.getRawParameterValue(layerID(n, "tone"))),
          octave(params.getRawParameterValue(layerID(n, "octave")))
    {
        for (int i = 0; i < 16; ++i)
            synth.addVoice(new Voice(tables(), grandBank(), *patch, *octave));
        synth.addSound(new FactorySound());
    }
    Engine synth;
    juce::CriticalSection importLock;
    juce::File sampleFile;
    int root = 60;
    std::atomic<float>* on;
    std::atomic<float>* patch;
    std::atomic<float>* level;
    std::atomic<float>* pan;
    std::atomic<float>* tone;
    std::atomic<float>* octave;
    juce::SmoothedValue<float> left, right, filter;
    float historyL = 0.f, historyR = 0.f;
    bool enabled = false;
};

const juce::StringArray Processor::performanceNames {
    "Grand + Warm Pad", "Velvet Keys", "Sanctuary", "Atmosphere", "Grand Ensemble", "Sunday Soul", "Crystal Grand", "Cathedral Air"
};

juce::String layerID(int layer, const char* field)
{
    return "layer" + juce::String(layer + 1) + "_" + field;
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::makeLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    StringArray names;
    for (const auto& patch : patches)
        names.add(patch.name);

    for (int i = 0; i < layerCount; ++i)
    {
        const auto label = "Layer " + String(i + 1) + " ";
        layout.add(std::make_unique<AudioParameterBool>(ParameterID { layerID(i, "on"), 1 }, label + "On", i < 2));
        layout.add(std::make_unique<AudioParameterChoice>(ParameterID { layerID(i, "patch"), 1 }, label + "Sound", names, defaultPatches[i]));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID { layerID(i, "level"), 1 }, label + "Level", NormalisableRange<float>(0.f, 1.f, .01f), i == 0 ? .74f : .36f));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID { layerID(i, "pan"), 1 }, label + "Pan", NormalisableRange<float>(-1.f, 1.f, .01f), 0.f));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID { layerID(i, "tone"), 1 }, label + "Tone", NormalisableRange<float>(0.f, 1.f, .01f), 1.f));
        layout.add(std::make_unique<AudioParameterInt>(ParameterID { layerID(i, "octave"), 1 }, label + "Octave", -2, 2, 0));
    }
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "master", 1 }, "Output", NormalisableRange<float>(0.f, 1.f, .01f), .78f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "space", 1 }, "Reverb Mix", NormalisableRange<float>(0.f, 1.f, .01f), .24f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "size", 1 }, "Reverb Size", NormalisableRange<float>(0.f, 1.f, .01f), .68f));
    return layout;
}

Processor::Processor()
    : AudioProcessor(BusesProperties().withOutput("Stereo Out", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "BMA", makeLayout())
{
    for (int i = 0; i < layerCount; ++i)
        layers[i] = std::make_unique<Layer>(parameters, i);

    master = parameters.getRawParameterValue("master");
    space = parameters.getRawParameterValue("space");
    size = parameters.getRawParameterValue("size");
    formats.registerBasicFormats();
    for (auto& sample : scope)
        sample.store(0.f, std::memory_order_relaxed);
}

Processor::~Processor() = default;

bool Processor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    return layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layout.getMainInputChannelSet() == juce::AudioChannelSet::disabled();
}

void Processor::prepareToPlay(double rate, int block)
{
    scratch.setSize(2, juce::jmax(1, block));
    midiWindow.ensureSize(4096);
    keyboard.reset();
    scopeStride = juce::jmax(1, static_cast<int>(rate / 3000.0));
    scopeCountdown = 0;
    room.setSampleRate(rate);
    room.reset();
    for (auto& layer : layers)
    {
        layer->synth.setCurrentPlaybackSampleRate(rate);
        layer->synth.allNotesOff(0, false);
        layer->left.reset(rate, .013);
        layer->right.reset(rate, .013);
        layer->filter.reset(rate, .020);
        layer->filter.setCurrentAndTargetValue(1.f);
        layer->historyL = layer->historyR = 0.f;
        layer->left.setCurrentAndTargetValue(0.f);
        layer->right.setCurrentAndTargetValue(0.f);
        layer->enabled = false;
    }
}

void Processor::processBlock(juce::AudioBuffer<float>& output, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const auto count = output.getNumSamples();
    output.clear();
    if (count == 0 || scratch.getNumSamples() == 0)
        return;

    keyboard.processNextMidiBuffer(midi, 0, count, true);
    if (!midi.isEmpty())
        midiActivity.fetch_add(1, std::memory_order_relaxed);
    for (auto& layer : layers)
    {
        const bool on = layer->on->load() > .5f;
        // Let held voices fade to zero when a layer is switched off mid-note.
        if (!on && !layer->enabled)
            continue;
        layer->enabled = true;

        const auto pan = layer->pan->load();
        const auto gain = on ? layer->level->load() : 0.f;
        layer->left.setTargetValue(gain * (1.f - juce::jmax(0.f, pan)));
        layer->right.setTargetValue(gain * (1.f + juce::jmin(0.f, pan)));
        const auto tone = layer->tone->load();
        const auto cutoff = 230.f * std::exp2(6.5f * tone);
        layer->filter.setTargetValue(tone >= .999f ? 1.f : 1.f - std::exp(
            -juce::MathConstants<float>::twoPi * cutoff / static_cast<float>(getSampleRate())));

        // Hosts can deliver blocks larger than their announced maximum.
        for (int start = 0; start < count; start += scratch.getNumSamples())
        {
            const auto length = juce::jmin(scratch.getNumSamples(), count - start);
            scratch.clear(0, length);
            // Give the synth a buffer whose sample indices match the MIDI timestamps.
            // For an oversized block, render the whole layer directly in small windows
            // using a timestamp-adjusted view of that window's MIDI.
            if (on && start == 0 && length == count)
                layer->synth.renderNextBlock(scratch, midi, 0, length);
            else
            {
                midiWindow.clear();
                if (on)
                    midiWindow.addEvents(midi, start, length, -start);
                layer->synth.renderNextBlock(scratch, midiWindow, 0, length);
            }
            auto* left = output.getWritePointer(0, start);
            auto* right = output.getWritePointer(1, start);
            const auto* sl = scratch.getReadPointer(0);
            const auto* sr = scratch.getReadPointer(1);
            for (int i = 0; i < length; ++i)
            {
                const auto coefficient = layer->filter.getNextValue();
                layer->historyL += coefficient * (sl[i] - layer->historyL);
                layer->historyR += coefficient * (sr[i] - layer->historyR);
                left[i] += layer->historyL * layer->left.getNextValue();
                right[i] += layer->historyR * layer->right.getNextValue();
            }
        }

        if (!on && !layer->left.isSmoothing() && !layer->right.isSmoothing())
        {
            layer->synth.allNotesOff(0, false);
            layer->historyL = layer->historyR = 0.f;
            layer->enabled = false;
        }
    }

    juce::Reverb::Parameters settings;
    settings.roomSize = size->load();
    settings.damping = .53f;
    settings.wetLevel = space->load() * .36f;
    settings.dryLevel = .5f;
    settings.width = .91f;
    room.setParameters(settings);
    auto* left = output.getWritePointer(0);
    auto* right = output.getWritePointer(1);
    room.processStereo(left, right, count);

    const float volume = master->load();
    float leftPeak = 0.f, rightPeak = 0.f;
    auto writeAt = scopeHead.load(std::memory_order_relaxed);
    for (int i = 0; i < count; ++i)
    {
        const auto softLimit = [volume](float x)
        {
            x *= volume;
            return x / std::sqrt(1.f + x * x);
        };
        left[i] = softLimit(left[i]);
        right[i] = softLimit(right[i]);
        leftPeak = juce::jmax(leftPeak, std::abs(left[i]));
        rightPeak = juce::jmax(rightPeak, std::abs(right[i]));
        if (--scopeCountdown <= 0)
        {
            scope[writeAt].store((left[i] + right[i]) * .5f, std::memory_order_relaxed);
            writeAt = (writeAt + 1) % scopeLength;
            scopeCountdown = scopeStride;
        }
    }
    scopeHead.store(writeAt, std::memory_order_release);
    const auto falloff = std::exp(-static_cast<float>(count) / static_cast<float>(getSampleRate() * .25));
    peaks[0].store(juce::jmax(leftPeak, peaks[0].load() * falloff));
    peaks[1].store(juce::jmax(rightPeak, peaks[1].load() * falloff));
}

bool Processor::loadSample(int layer, const juce::File& file, int root)
{
    if (!juce::isPositiveAndBelow(layer, layerCount))
        return false;
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples < 2
        || reader->lengthInSamples > juce::jmin(4000000.0, reader->sampleRate * 30.0))
        return false;

    auto sound = std::make_unique<SampleSound>();
    sound->recording.rate = reader->sampleRate;
    sound->recording.root = juce::jlimit(0, 127, root);
    sound->recording.audio.setSize(juce::jlimit(1, 2, static_cast<int>(reader->numChannels)),
                         static_cast<int>(reader->lengthInSamples));
    if (!reader->read(&sound->recording.audio, 0, sound->recording.audio.getNumSamples(), 0, true, true))
        return false;

    auto& part = *layers[layer];
    const juce::ScopedLock guard(part.importLock);
    part.root = sound->recording.root;
    part.sampleFile = file;
    part.synth.replaceSound(sound.release());
    return true;
}

void Processor::clearSample(int layer)
{
    auto& part = *layers[layer];
    const juce::ScopedLock guard(part.importLock);
    if (part.sampleFile == juce::File())
        return;
    part.sampleFile = juce::File();
    part.synth.replaceSound(new FactorySound());
}

juce::String Processor::sampleName(int layer)
{
    const auto& part = *layers[layer];
    const juce::ScopedLock guard(part.importLock);
    return part.sampleFile.getFileNameWithoutExtension();
}

void Processor::getStateInformation(juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    for (int i = 0; i < layerCount; ++i)
    {
        const auto& part = *layers[i];
        const juce::ScopedLock guard(part.importLock);
        state.setProperty(layerID(i, "sample"), part.sampleFile.getFullPathName(), nullptr);
        state.setProperty(layerID(i, "root"), part.root, nullptr);
    }
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destination);
}

void Processor::setStateInformation(const void* data, int bytes)
{
    auto xml = getXmlFromBinary(data, bytes);
    if (xml == nullptr || !xml->hasTagName(parameters.state.getType().toString()))
        return;
    const auto state = juce::ValueTree::fromXml(*xml);
    parameters.replaceState(state);
    for (int i = 0; i < layerCount; ++i)
    {
        const auto path = state.getProperty(layerID(i, "sample")).toString();
        if (path.isEmpty() || !loadSample(i, juce::File(path), static_cast<int>(state.getProperty(layerID(i, "root"), 60))))
            clearSample(i);
    }
}

void Processor::applyPerformance(int index)
{
    if (!juce::isPositiveAndBelow(index, static_cast<int>(std::size(performances))))
        return;
    const auto set = [this](const juce::String& id, float value)
    {
        auto* p = parameters.getParameter(id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(value));
        p->endChangeGesture();
    };
    for (int i = 0; i < layerCount; ++i)
    {
        const auto mix = i < 4 ? performances[index][i] : Mix { -1, 0, 0 };
        clearSample(i);
        set(layerID(i, "on"), mix.patch >= 0 ? 1.f : 0.f);
        set(layerID(i, "patch"), static_cast<float>(mix.patch >= 0 ? mix.patch : defaultPatches[i]));
        set(layerID(i, "level"), mix.patch >= 0 ? mix.level : .36f);
        set(layerID(i, "pan"), mix.pan);
        set(layerID(i, "tone"), 1.f);
        set(layerID(i, "octave"), 0.f);
    }
    set("space", (index == 3 || index == 7) ? .49f : .24f);
    set("size", (index == 3 || index == 7) ? .86f : .68f);
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new bma::Processor();
}
