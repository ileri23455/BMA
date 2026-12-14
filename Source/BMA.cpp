#include "BMA.h"
#include "GrandAssets.h"
#include "StageAssets.h"
#include "PaletteAssets.h"
#include "BowsAssets.h"
#include "WorshipAssets.h"
#include <map>
#include <cmath>
#include <string_view>

namespace bma
{
namespace
{
constexpr int tableSize = 1024;
constexpr int bandCount = 11;
enum Wave { sine, saw, pulse, pianoBody, pianoHammer, reed, organ, vowelOpen, vowelRound, triangle, waveCount };

struct BellPartialProfile
{
    float first, second, hammer;
    float firstLevel, secondLevel, hammerDepth;
    float strikeDecay, bodyDecay, shimmerDecay;
};

// Each model has its own resonant frequencies and decay rates.
constexpr BellPartialProfile producerBells[] {
    { 2.00f, 3.00f, 4.00f, .22f, .12f, .30f, 11.f, 1.4f, 3.8f },
    { 2.01f, 4.18f, 5.73f, .25f, .17f, .50f, 16.f, 1.7f, 6.1f }, // crystal
    { 3.02f, 6.91f, 8.33f, .29f, .19f, .39f, 26.f, 2.7f, 9.0f }, // clockwork
    { 1.99f, 3.62f, 5.06f, .26f, .11f, .62f, 39.f, 6.0f, 13.f }, // pocket
    { 2.01f, 3.91f, 3.12f, .18f, .11f, .35f, 12.f, 1.25f, 4.2f }, // velour
    { 2.00f, 3.06f, 5.03f, .31f, .18f, .55f, 22.f, 1.9f, 6.8f }, // tines
    { 2.44f, 4.09f, 6.83f, .29f, .15f, .42f, 13.f, .73f, 2.9f }, // impact
};

struct Tables
{
    std::array<std::array<std::array<float, tableSize + 1>, bandCount>, waveCount> data {};
    Tables()
    {
        constexpr float piano[] { .78f, .29f, .21f, .14f, .11f, .095f, .065f, .048f };
        constexpr float drawbars[] { .7f, .55f, .30f, .18f, .10f, .09f, .03f, .14f };
        constexpr float open[] { .34f, .46f, .53f, .29f, .18f, .16f, .09f, .07f };
        constexpr float round[] { .69f, .44f, .19f, .08f, .12f, .04f, .02f, .01f };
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
                    h <= 8 ? drawbars[h - 1] : 0.f,
                    h <= 8 ? open[h - 1] : 0.f,
                    h <= 8 ? round[h - 1] : 0.f,
                    h % 2 == 0 ? 0.f : (h % 4 == 1 ? 1.f : -1.f) / (h * h)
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
    std::array<std::vector<int16_t>, 2> factory;
    juce::AudioBuffer<float> imported;
    int samples() const noexcept { return factory[0].empty() ? imported.getNumSamples() : static_cast<int>(factory[0].size()); }
    int channels() const noexcept { return factory[0].empty() ? imported.getNumChannels() : factory[1].empty() ? 1 : 2; }

    float read(int channel, double position) const noexcept
    {
        const auto index = static_cast<int>(position);
        const auto fraction = static_cast<float>(position - index);
        if (!factory[0].empty())
        {
            const auto* pcm = factory[static_cast<size_t>(channel)].data();
            const float previous = pcm[index > 0 ? index - 1 : index];
            const float current = pcm[index];
            const float next = pcm[index + 1];
            const float following = pcm[juce::jmin(index + 2, samples() - 1)];
            const float slope = .5f * (next - previous);
            const float curvature = previous - 2.5f * current + 2.f * next - .5f * following;
            const float cubic = .5f * (following - previous) + 1.5f * (current - next);
            return (current + fraction * (slope + fraction * (curvature + fraction * cubic))) / 32768.f;
        }
        const auto* pcm = imported.getReadPointer(channel);
        return pcm[index] + fraction * (pcm[index + 1] - pcm[index]);
    }

    double rate = 44100;
    int root = 60;
    double loopStart = 0.0, loopEnd = 0.0;
};

bool loadRecording(Recording& recording, juce::OggVorbisAudioFormat& format, const char* data, int length)
{
    if (data == nullptr || length == 0)
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(
        format.createReaderFor(new juce::MemoryInputStream(data, static_cast<size_t>(length), false), true));
    if (reader == nullptr || reader->lengthInSamples < 2)
        return false;

    recording.rate = reader->sampleRate;
    juce::AudioBuffer<float> decoded(juce::jlimit(1, 2, static_cast<int>(reader->numChannels)),
                                     static_cast<int>(reader->lengthInSamples));
    if (!reader->read(&decoded, 0, decoded.getNumSamples(), 0, true, true))
        return false;
    for (int channel = 0; channel < decoded.getNumChannels(); ++channel)
    {
        const auto* input = decoded.getReadPointer(channel);
        auto& pcm = recording.factory[static_cast<size_t>(channel)];
        pcm.resize(static_cast<size_t>(decoded.getNumSamples()));
        for (int i = 0; i < decoded.getNumSamples(); ++i)
            pcm[i] = static_cast<int16_t>(juce::roundToInt(32767.f * juce::jlimit(-1.f, 1.f, input[i])));
    }
    return true;
}

constexpr int grandRoots[] { 21, 24, 27, 30, 33, 36, 39, 42, 45, 48, 51, 54, 57, 60, 63, 66, 69, 72, 75, 78, 81, 84, 87, 90, 93, 96, 99, 102, 105, 108 };
constexpr int grandVelocities[] { 2, 4, 6, 9, 12, 15 };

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
                auto& slot = takes[key][velocity];
                slot.root = grandRoots[key];
                loadRecording(slot, format, data, length);
            }
        }
    }

    const Recording* choose(int note, float velocity, const Recording** upper, float& upperMix) const noexcept
    {
        if (note < 21 || note > 108)
            return nullptr;

        const auto closest = static_cast<size_t>((note - grandRoots[0] + 1) / 3);
        constexpr float thresholds[] { .22f, .38f, .54f, .69f, .84f };
        auto zone = static_cast<size_t>(std::upper_bound(std::begin(thresholds), std::end(thresholds), velocity)
                                       - std::begin(thresholds));
        if (upper != nullptr)
        {
            constexpr float transition = .045f;
            for (size_t boundary = 0; boundary < std::size(thresholds); ++boundary)
            {
                if (std::abs(velocity - thresholds[boundary]) >= transition)
                    continue;

                const auto& lowerTake = takes[closest][boundary];
                const auto& upperTake = takes[closest][boundary + 1];
                if (lowerTake.samples() > 1 && upperTake.samples() > 1)
                {
                    zone = boundary;
                    *upper = &upperTake;
                    const float t = (velocity - thresholds[boundary] + transition) / (2.f * transition);
                    upperMix = t * t * (3.f - 2.f * t);
                }
                break;
            }
        }
        const auto& take = takes[closest][zone];
        return take.samples() > 1 ? &take : nullptr;
    }

private:
    std::array<std::array<Recording, std::size(grandVelocities)>, std::size(grandRoots)> takes;
};

const GrandBank& grandBank()
{
    static const GrandBank bank;
    return bank;
}

struct StageRegion
{
    const Recording* recording;
    int lowKey, highKey, lowVelocity, highVelocity, root, tune;
    float gain;
};

class StageBank
{
public:
    StageBank()
    {
        addRegions(StageAssets::StageMap_txt, StageAssets::StageMap_txtSize, StageAssets::getNamedResource);
        addRegions(PaletteAssets::PaletteMap_txt, PaletteAssets::PaletteMap_txtSize, PaletteAssets::getNamedResource);
        addRegions(BowsAssets::BowsMap_txt, BowsAssets::BowsMap_txtSize, BowsAssets::getNamedResource);
        addRegions(WorshipAssets::WorshipMap_txt, WorshipAssets::WorshipMap_txtSize, WorshipAssets::getNamedResource);
    }

    const StageRegion* choose(SampleBank bank, int note, float velocity) const noexcept
    {
        const auto force = juce::jlimit(1, 127, juce::roundToInt(velocity * 127.f));
        for (const auto& region : regions[static_cast<size_t>(bank)])
            if (note >= region.lowKey && note <= region.highKey
                && force >= region.lowVelocity && force <= region.highVelocity)
                return &region;

        return nullptr;
    }

private:
    void addRegions(const char* map, int bytes, const char* (*findAsset)(const char*, int&))
    {
        juce::OggVorbisAudioFormat format;
        const auto mapping = juce::String::fromUTF8(map, bytes);
        const juce::StringArray names {
            "", "wurli", "pianet", "electricGrand", "ensemble", "ocarina", "pocketOcarina", "recorder",
            "flute", "piccolo", "clarinet", "oboe", "bassoon", "trumpet", "horn", "trombone",
            "harp", "vibes", "marimba", "mbira", "cello",
            "violinSolo", "violinSoloPizz", "violinSoloTrem", "violinSoloSpic", "violinPizz", "violinTrem",
            "violinSpic", "celloPizz", "celloTrem", "celloSolo", "celloSoloPizz", "studioGrand",
            "knight", "yamahaUpright", "pipeQuiet", "pipeFull", "glock",
            "tubularBright", "tubularDeep", "handChime", "bellTree"
        };
        for (const auto& row : juce::StringArray::fromLines(mapping))
        {
            juce::StringArray fields;
            fields.addTokens(row, "\t", "");
            if (fields.size() != 11)
                continue;

            const auto group = names.indexOf(fields[0]);
            if (group <= 0)
                continue;

            auto& take = recordings[fields[5]];
            if (take.samples() == 0)
            {
                int length = 0;
                const auto* data = findAsset(fields[5].toRawUTF8(), length);
                if (!loadRecording(take, format, data, length))
                    continue;

                take.loopStart = fields[9].getDoubleValue() * take.rate;
                take.loopEnd = juce::jmin(fields[10].getDoubleValue() * take.rate,
                                          static_cast<double>(take.samples() - 2));
            }

            regions[static_cast<size_t>(group)].push_back({
                &take, fields[1].getIntValue(), fields[2].getIntValue(), fields[3].getIntValue(),
                fields[4].getIntValue(), fields[6].getIntValue(), fields[7].getIntValue(), fields[8].getFloatValue()
            });
        }
    }

    std::map<juce::String, Recording> recordings;
    std::array<std::vector<StageRegion>, static_cast<size_t>(SampleBank::count)> regions;
};

const StageBank& stageBank()
{
    static const StageBank bank;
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
    Engine(const std::atomic<float>& low, const std::atomic<float>& high) : lowNote(low), highNote(high) {}

    void noteOn(int channel, int note, float velocity) override
    {
        if (note >= juce::roundToInt(lowNote.load()) && note <= juce::roundToInt(highNote.load()))
            juce::Synthesiser::noteOn(channel, note, velocity);
    }

    void replaceSound(juce::SynthesiserSound* source)
    {
        const juce::ScopedLock guard(lock);
        allNotesOff(0, false);
        clearSounds();
        addSound(source);
    }

    void trackExpression(const juce::MidiBuffer& midi)
    {
        for (const auto event : midi)
        {
            const auto message = event.getMessage();
            if (message.isPitchWheel() || message.isControllerOfType(1) || message.isControllerOfType(121))
                handleMidiEvent(message);
        }
    }

    void handleController(int channel, int type, int value) override
    {
        if ((type == 1 || type == 121) && juce::isPositiveAndBelow(channel - 1, 16))
            modulation[static_cast<size_t>(channel - 1)] = type == 1 ? value : 0;
        juce::Synthesiser::handleController(channel, type, value);
    }

    const std::array<int, 16>& modulationValues() const noexcept { return modulation; }

private:
    void handleMidiEvent(const juce::MidiMessage& midi) override
    {
        if (midi.isControllerOfType(121))
            juce::Synthesiser::handleMidiEvent(juce::MidiMessage::pitchWheel(midi.getChannel(), 8192));
        juce::Synthesiser::handleMidiEvent(midi);
    }

    const std::atomic<float>& lowNote;
    const std::atomic<float>& highNote;
    std::array<int, 16> modulation {};
};

int combinedPatch(const std::atomic<float>& original, const std::atomic<float>& expansion) noexcept
{
    const int bankValue = juce::roundToInt(expansion.load());
    return bankValue == 0 ? juce::roundToInt(original.load()) : legacyPatchCount + bankValue - 1;
}

struct Voice final : juce::SynthesiserVoice
{
    Voice(const Tables& waveTables, const GrandBank& grand, const StageBank& stage,
          std::atomic<float>& selection, std::atomic<float>& expansion,
          std::atomic<float>& shift, std::atomic<float>& globalShift, std::atomic<float>& globalOctaveShift,
          const std::array<int, 16>& channels)
        : tables(waveTables), piano(grand), stageSounds(stage), patchIndex(selection), expansionIndex(expansion),
          octave(shift), transpose(globalShift), globalOctave(globalOctaveShift), channelModulation(channels) {}
    bool canPlaySound(juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<FactorySound*>(sound) != nullptr || dynamic_cast<SampleSound*>(sound) != nullptr;
    }

    void startNote(int note, float velocity, juce::SynthesiserSound* sound, int wheel) override
    {
        const auto octaves = juce::roundToInt(octave.load()) + juce::roundToInt(globalOctave.load());
        note += 12 * octaves + juce::roundToInt(transpose.load());
        if (!juce::isPositiveAndBelow(note, 128))
        {
            finish();
            return;
        }
        const int index = combinedPatch(patchIndex, expansionIndex);
        const bool worshipCollection = index >= legacyPatchCount;
        patch = &patches[index];
        const auto* imported = dynamic_cast<SampleSound*>(sound);
        const auto* region = imported == nullptr ? stageSounds.choose(patch->bank, note, velocity) : nullptr;
        factoryGrand = imported == nullptr && region == nullptr && patch->bank == SampleBank::none
            && patch->tone == Tone::piano;
        const auto playingVelocity = juce::jlimit(0.f, 1.f, velocity + (patch->colour - .67f) * .28f);
        velocitySample = nullptr;
        velocityMix = 0.f;
        sample = imported != nullptr ? &imported->recording
            : region != nullptr ? region->recording
            : factoryGrand ? piano.choose(note, playingVelocity, worshipCollection ? &velocitySample : nullptr, velocityMix) : nullptr;
        factoryGrand = factoryGrand && sample != nullptr;
        factoryStage = region != nullptr;
        paletteRecording = factoryStage && patch->bank >= SampleBank::ocarina;
        filteredL = filteredR = 0.f;
        const auto rate = static_cast<float>(getSampleRate());
        const auto cutoff = factoryGrand ? 2300.f + 12500.f * patch->colour + 4400.f * velocity
                                       : 1600.f + 9200.f * patch->colour + 4600.f * velocity;
        const auto softenedCutoff = cutoff * (1.f - .67f * patch->warmth);
        sampleFilter = 1.f - std::exp(-juce::MathConstants<float>::twoPi * softenedCutoff / rate);
        hz = static_cast<float>(juce::MidiMessage::getMidiNoteInHertz(note));
        strength = velocity * (.30f + .70f * velocity);
        if (factoryGrand)
            strength = .37f + .67f * velocity;
        if (patch->tone == Tone::pad)
            strength = .20f + .32f * velocity;
        if (factoryStage)
            strength = .24f + .76f * velocity;

        touch = velocity;
        modulation.reset(rate, .035);
        for (int channel = 1; channel <= 16; ++channel)
            if (isPlayingChannel(channel))
                modulation.setCurrentAndTargetValue(channelModulation[static_cast<size_t>(channel - 1)] / 127.f);
        expressionPhase = 0.f;
        phase = phaseB = phaseC = upper = 0.f;
        lfo = (note % 13) / 13.f;
        elapsed = 0.f;
        strikeEnv = bodyEnv = shimmerEnv = 1.f;
        analogL = analogR = paddedL = paddedR = 0.f;
        const auto padCutoff = juce::jlimit(180.f, 6000.f, 140.f + hz * 1.35f
            + (720.f + 250.f * velocity) * patch->colour * (1.f - .72f * patch->warmth));
        toneCoefficient = 1.f - std::exp(-juce::MathConstants<float>::twoPi * padCutoff / rate);
        if (patch->tone == Tone::pad)
        {
            phaseB = .11f + (note % 7) * .047f;
            phaseC = .79f - (note % 5) * .061f;
        }
        fmBandwidth = juce::jlimit(.17f, 1.f, rate / (hz * 60.f));
        strikeDecay = std::exp(-(4.9f + 5.2f * patch->colour + hz * .003f) / rate);
        bodyDecay = std::exp(-(.65f + .8f * patch->motion + hz * .001f) / rate);
        shimmerDecay = std::exp(-(1.5f + patch->colour * 2.5f + hz * .002f) / rate);
        if (patch->bellVoice != BellVoice::classic)
        {
            const auto& model = producerBells[static_cast<size_t>(patch->bellVoice)];
            strikeDecay = std::exp(-(model.strikeDecay + .002f * hz) / rate);
            bodyDecay = std::exp(-(model.bodyDecay + .0005f * hz) / rate);
            shimmerDecay = std::exp(-(model.shimmerDecay + .001f * hz) / rate);
        }
        samplePos = 0.0;
        sampleGain = factoryGrand ? 2.85f : 1.f;
        if (factoryStage)
        {
            const bool bowed = patch->bank == SampleBank::ensemble || patch->bank == SampleBank::cello;
            const bool newPiano = patch->bank == SampleBank::knight || patch->bank == SampleBank::yamahaUpright;
            sampleGain = region->gain * (newPiano ? 1.9f : paletteRecording ? 2.5f : bowed ? 1.8f : 2.25f);
        }

        sampleRatio = 0.0;
        crossfade = 0.0;
        if (sample != nullptr)
        {
            const auto root = factoryStage ? region->root : sample->root;
            const auto fine = factoryStage ? region->tune / 100.0 : 0.0;
            sampleRatio = sample->rate / getSampleRate() * std::exp2((note - root + fine) / 12.0);
            if (sample->loopEnd > sample->loopStart)
                crossfade = juce::jmin(.18 * sample->rate, (sample->loopEnd - sample->loopStart) * .25);
        }

        grainSource = nullptr;
        padAirL = padAirR = 0.f;
        if (sample == nullptr && (patch->texture == Texture::granular || patch->tone == Tone::pad))
        {
            const auto body = patch->tone != Tone::pad ? SampleBank::ensemble
                : patch->padVoice == PadVoice::organ ? SampleBank::pipeQuiet
                : note < 54 ? SampleBank::cello : SampleBank::ensemble;
            if (const auto* bowed = stageSounds.choose(body, juce::jlimit(45, 100, note), velocity))
            {
                grainSource = bowed->recording;
                grainStep = grainSource->rate / rate * std::exp2((note - bowed->root + bowed->tune / 100.0) / 12.0);
                padRecordingGain = juce::jlimit(.6f, 4.f, 2.f * bowed->gain);
                if (patch->motion > .85f)
                    grainStep = -grainStep;
                grainLength = juce::jmax(1, juce::roundToInt(rate * (.31f - .16f * patch->colour)));
                noiseSeed = 2166136261u ^ static_cast<uint32_t>(note * 257 + juce::roundToInt(velocity * 255.f));
                for (size_t i = 0; i < grains.size(); ++i)
                    restartGrain(grains[i], grainLength * static_cast<int>(i) / static_cast<int>(grains.size()));
            }
        }

        band = juce::jlimit(0, bandCount - 1, static_cast<int>(std::ceil(std::log2(hz * 1.16f / 18.f * 48000.f / static_cast<float>(getSampleRate())))));
        env.reset();
        env.setSampleRate(getSampleRate());
        const bool shapedSample = paletteRecording || (factoryStage && patch->bank == SampleBank::ensemble)
            || (worshipCollection && (factoryGrand || factoryStage));
        if (sample == nullptr || shapedSample)
            env.setParameters({ patch->attack, patch->decay, patch->sustain, patch->release });
        else
            env.setParameters({ .002f, .20f, 1.f, (factoryGrand || factoryStage) ? patch->release : .42f });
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

    void controllerMoved(int type, int value) override
    {
        if (type == 1 || type == 121)
            modulation.setTargetValue(type == 1 ? value / 127.f : 0.f);
    }

    void renderNextBlock(juce::AudioBuffer<float>& out, int start, int count) override
    {
        if (!isVoiceActive())
            return;

        const auto invRate = static_cast<float>(1.0 / getSampleRate());
        const auto step = hz * bend * invRate;
        const auto colour = patch->colour;
        const auto motion = patch->motion;
        const auto detune = patch->tone == Tone::pad ? 1.001f + .0045f * motion : 1.002f + .012f * motion;
        const auto stereo = .40f + 1.11f * patch->width;
        const auto& bell = producerBells[static_cast<size_t>(patch->bellVoice)];
        const bool producerBell = patch->bellVoice != BellVoice::classic;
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

            const auto mod = modulation.getNextValue();
            const auto vibrato = mod * tables.read(sine, 0, expressionPhase);
            const auto expressiveStep = step * (1.f + .012f * vibrato);
            advance(expressionPhase, 5.3f * invRate);
            float l = 0.f, r = 0.f;
            if (sample != nullptr)
            {
                const int index = static_cast<int>(samplePos);
                if (index >= sample->samples() - 1)
                {
                    finish();
                    break;
                }
                l = sample->read(0, samplePos);
                r = sample->read(sample->channels() - 1, samplePos);
                if (crossfade > 0.0 && samplePos >= sample->loopEnd - crossfade)
                {
                    const auto intoFade = samplePos - (sample->loopEnd - crossfade);
                    const auto mixedPosition = sample->loopStart + intoFade;
                    const float mix = static_cast<float>(intoFade / crossfade);
                    l += mix * (sample->read(0, mixedPosition) - l);
                    r += mix * (sample->read(sample->channels() - 1, mixedPosition) - r);
                }

                if (velocitySample != nullptr)
                {
                    // Both Salamander takes at this root share the same sample rate and pitch.
                    const float upperL = index < velocitySample->samples() - 1 ? velocitySample->read(0, samplePos) : 0.f;
                    const float upperR = index < velocitySample->samples() - 1
                        ? velocitySample->read(velocitySample->channels() - 1, samplePos) : 0.f;
                    l += velocityMix * (upperL - l);
                    r += velocityMix * (upperR - r);
                }

                if (factoryGrand || factoryStage)
                {
                    filteredL += sampleFilter * (l - filteredL);
                    filteredR += sampleFilter * (r - filteredR);
                    l = filteredL * sampleGain;
                    r = filteredR * sampleGain;
                }

                float voiceVibrato = 0.f;
                const bool electricKeys = factoryStage && patch->bank <= SampleBank::electricGrand;
                if (electricKeys || (factoryStage && patch->bank == SampleBank::vibes))
                {
                    const auto movement = tables.read(sine, 0, lfo) * (.08f + .24f * motion);
                    l *= 1.f + movement;
                    r *= 1.f - movement;
                    advance(lfo, (3.f + 3.f * motion) * invRate);
                }
                else if (paletteRecording && (patch->tone == Tone::wind || patch->tone == Tone::brass))
                {
                    voiceVibrato = tables.read(sine, 0, lfo) * (.0025f * motion) * juce::jlimit(0.f, 1.f, elapsed * 2.5f);
                    advance(lfo, (4.4f + 1.4f * motion) * invRate);
                    elapsed += invRate;
                }

                samplePos += sampleRatio * bend * (1.f + .012f * vibrato + voiceVibrato);
                if (crossfade > 0.0 && samplePos >= sample->loopEnd)
                    samplePos = sample->loopStart + crossfade + samplePos - sample->loopEnd;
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
                        // A sustained carrier, a detuned tine carrier, and a short strike stack.
                        const auto tineIndex = fmBandwidth * (.08f + colour * (.12f + .38f * touch)) * bodyEnv;
                        const auto strikeIndex = fmBandwidth * colour * (.1f + .64f * touch * touch) * strikeEnv;
                        const auto hammer = osc(sine, upper + .19f * osc(sine, phaseC));
                        const auto body = osc(sine, phase + tineIndex * osc(sine, phaseB) + strikeIndex * hammer);
                        const auto sparkle = osc(sine, phaseB + .23f * colour * bodyEnv * osc(sine, phaseC));
                        const auto core = .69f * body + .11f * fundamental + .17f * bodyEnv * sparkle;
                        const auto tremolo = vibrato * motion * .28f;
                        l = core * (.93f + tremolo);
                        r = core * (.93f - tremolo);
                        break;
                    }
                    case Tone::reed:
                        l = r = (.64f * fundamental + .42f * colour * touch * osc(reed, phase)) * (.86f + .12f * vibrato);
                        break;
                    case Tone::pad:
                    case Tone::strings:
                        renderPad(l, r, fundamental, colour, motion, vibrato);
                        break;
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
                        if (producerBell)
                        {
                            const auto force = .23f + .77f * touch * touch;
                            const auto index = bell.hammerDepth * colour * force * strikeEnv * fmBandwidth;
                            const auto strike = osc(sine, upper);
                            const auto core = osc(sine, phase + index * strike);
                            const auto first = osc(sine, phaseB) * bell.firstLevel * bodyEnv;
                            const auto air = bell.secondLevel * (.38f + .62f * colour) * shimmerEnv;
                            const auto spread = (.01f + .04f * motion) * vibrato;
                            l = .66f * core + first + air * osc(sine, phaseC + spread);
                            r = .66f * core + first + air * osc(sine, phaseC - spread);
                            break;
                        }

                        const auto strike = fmBandwidth * (.10f + .53f * touch * touch) * colour * strikeEnv;
                        const auto partial = .33f * colour * bodyEnv;
                        const auto core = osc(sine, phase + strike * osc(sine, upper + .19f * osc(sine, phaseC)));
                        const auto octaveTone = .24f * osc(sine, phase * 2.f) * shimmerEnv;
                        const auto low = osc(sine, phaseB + .11f * strikeEnv * osc(sine, upper));
                        const auto high = osc(sine, phaseC);
                        l = .58f * core + octaveTone + partial * (.76f * low + .18f * high);
                        r = .58f * core + octaveTone + partial * (.40f * low + .54f * high);
                        break;
                    }
                    case Tone::texture:
                        renderTexture(l, r, fundamental, colour, motion, vibrato);
                        break;
                    case Tone::bass:
                    {
                        const auto harmonics = (.12f + .65f * colour) * (.63f + .37f * strikeEnv);
                        l = r = fundamental * .77f + osc(saw, phase) * harmonics + .09f * osc(sine, phase * 2.f);
                        break;
                    }
                    case Tone::wind:
                        l = r = fundamental * .74f + osc(reed, phase) * (.08f + .21f * colour * touch);
                        break;
                    case Tone::brass:
                        l = r = fundamental * .45f + osc(saw, phase) * (.27f + .39f * colour * touch);
                        break;
                    case Tone::pluck:
                        l = r = .70f * fundamental + .18f * bodyEnv * osc(sine, phase * 2.f)
                            + .14f * strikeEnv * osc(sine, phase * 3.f);
                        break;
                    case Tone::count:
                        break;
                }
                const float vibratoDepth = patch->tone == Tone::strings ? .004f : .0006f * motion;
                advance(phase, expressiveStep * (1.f + vibratoDepth * vibrato));
                if (producerBell)
                {
                    advance(phaseB, expressiveStep * bell.first);
                    advance(phaseC, expressiveStep * bell.second);
                    advance(upper, expressiveStep * bell.hammer);
                }
                else if (patch->tone == Tone::bell || patch->texture == Texture::glass)
                {
                    advance(phaseB, expressiveStep * (2.01f + .38f * motion));
                    advance(phaseC, expressiveStep * (2.74f + .91f * colour));
                    advance(upper, expressiveStep * (3.4f + .73f * motion));
                }
                else if (patch->tone == Tone::tine)
                {
                    advance(phaseB, expressiveStep * (1.997f + .015f * colour));
                    advance(phaseC, expressiveStep * (3.f + .023f * motion));
                    advance(upper, expressiveStep * (4.997f + .033f * colour));
                }
                else
                {
                    advance(phaseB, expressiveStep * detune);
                    advance(phaseC, expressiveStep / detune);
                    if (patch->tone == Tone::pad || patch->tone == Tone::strings)
                        advance(upper, expressiveStep * (patch->padVoice == PadVoice::fifth ? 1.5f : 2.f));
                }
                float movement = 2.8f + motion * 5.f;
                if (patch->tone == Tone::pad || patch->tone == Tone::texture)
                    movement = patch->texture == Texture::pulse ? .6f + motion * 3.6f : .11f + motion * .65f;
                advance(lfo, movement * invRate);
                elapsed += invRate;
                strikeEnv *= strikeDecay;
                bodyEnv *= bodyDecay;
                shimmerEnv *= shimmerDecay;
            }

            const auto mid = (l + r) * .5f;
            const auto side = (l - r) * .5f * (patch->width == .50f ? 1.f : stereo);
            left[i] += (mid + side) * amplitude;
            right[i] += (mid - side) * amplitude;
        }
    }

private:
    void renderPad(float& l, float& r, float fundamental, float colour, float motion, float swell)
    {
        const auto osc = [this](Wave wave, float p) { return tables.read(wave, band, p); };
        const auto overtone = tables.read(sine, 0, upper);
        const auto core = osc(triangle, phase);
        float centre = .48f * core + .16f * fundamental;
        auto leftWave = osc(triangle, phaseB);
        auto rightWave = osc(triangle, phaseC);
        const auto blendWaves = [&](Wave wave, float mix)
        {
            leftWave += mix * (osc(wave, phaseB) - leftWave);
            rightWave += mix * (osc(wave, phaseC) - rightWave);
        };

        switch (patch->tone == Tone::strings ? PadVoice::bowed : patch->padVoice)
        {
            case PadVoice::warm:
                centre += (.08f + .10f * colour) * overtone;
                break;
            case PadVoice::velvet:
                blendWaves(saw, .26f + .27f * colour);
                centre *= .75f;
                break;
            case PadVoice::air:
                blendWaves(sine, .8f);
                centre = .30f * core + (.22f + .12f * swell) * overtone;
                break;
            case PadVoice::organ:
                blendWaves(organ, .47f);
                centre = .28f * fundamental + .31f * osc(organ, phase);
                break;
            case PadVoice::bowed:
                blendWaves(saw, .49f + .29f * colour);
                centre *= .65f;
                break;
            case PadVoice::choir:
                blendWaves(vowelRound, .61f + .18f * swell);
                centre = .34f * fundamental + .28f * osc(vowelRound, phase);
                break;
            case PadVoice::glass:
                centre = .40f * osc(sine, phase + (.18f + .11f * swell) * overtone) + .11f * overtone;
                break;
            case PadVoice::drift:
                leftWave = osc(triangle, phaseB + .06f * swell);
                rightWave = osc(triangle, phaseC - .07f * swell);
                break;
            case PadVoice::fifth:
                blendWaves(vowelRound, .20f);
                centre += .28f * overtone;
                break;
            case PadVoice::octave:
                centre = .37f * core + .30f * overtone;
                break;
            case PadVoice::pulse:
                blendWaves(pulse, .56f);
                centre *= .72f + .19f * swell;
                break;
            case PadVoice::halo:
                centre += (.20f + .13f * swell) * overtone;
                blendWaves(sine, .55f);
                break;
            case PadVoice::satin:
                leftWave = osc(triangle, phaseB + .08f * swell);
                rightWave = osc(triangle, phaseC - .08f * swell);
                centre = .38f * fundamental + .18f * core + .12f * overtone;
                break;
            case PadVoice::vowel:
            {
                const auto open = .38f + .25f * swell + .20f * touch;
                const auto vowel = [&](float p)
                {
                    const auto closed = osc(vowelRound, p);
                    return closed + open * (osc(vowelOpen, p) - closed);
                };
                centre = .29f * fundamental + .36f * vowel(phase);
                leftWave = vowel(phaseB);
                rightWave = vowel(phaseC);
                break;
            }
            case PadVoice::ember:
                blendWaves(saw, .18f + .49f * colour * touch);
                centre = .46f * core + (.08f + .17f * touch) * overtone;
                break;
        }

        const auto cutoff = toneCoefficient * (.83f + (.08f + .09f * motion) * swell + .12f * touch);
        const auto spread = .23f + .09f * swell * motion;
        analogL += cutoff * (centre + spread * leftWave + .12f * rightWave - analogL);
        analogR += cutoff * (centre + spread * rightWave + .12f * leftWave - analogR);
        paddedL += cutoff * (analogL - paddedL);
        paddedR += cutoff * (analogR - paddedR);
        l = paddedL;
        r = paddedR;
        if (grainSource != nullptr && patch->tone == Tone::pad)
        {
            float recordedL = 0.f, recordedR = 0.f;
            const auto amount = patch->padVoice == PadVoice::bowed || patch->padVoice == PadVoice::organ ? .48f : .23f;
            renderGrains(recordedL, recordedR, swell);
            padAirL += cutoff * (recordedL - padAirL);
            padAirR += cutoff * (recordedR - padAirR);
            l = (.92f - amount * .24f) * l + amount * padRecordingGain * padAirL;
            r = (.92f - amount * .24f) * r + amount * padRecordingGain * padAirR;
        }
    }

    struct Grain
    {
        double position = 0.0, speed = 0.0;
        int age = 0;
    };

    void restartGrain(Grain& grain, int age)
    {
        // Seeded per note so repeated patches have repeatable grain envelopes.
        noiseSeed = noiseSeed * 1664525u + 1013904223u;
        const double random = static_cast<double>(noiseSeed >> 8) / 16777216.0;
        const auto speed = grainStep * (.985 + random * .03);
        const auto length = static_cast<double>(grainSource->samples() - 3);
        const auto travel = std::abs(speed) * grainLength;
        grain.age = age;
        grain.speed = travel < length ? speed : std::copysign(length / grainLength, speed);
        const auto distance = std::abs(grain.speed) * grainLength;
        const auto first = juce::jmin(length - distance, grainSource->rate * .7);
        const auto last = juce::jmax(first, length - distance);
        const auto base = first + (last - first) * random;
        grain.position = base + (grain.speed < 0.0 ? distance : 0.0) + grain.speed * age;
    }

    void renderGrains(float& l, float& r, float vibrato)
    {
        for (size_t i = 0; i < grains.size(); ++i)
        {
            auto& grain = grains[i];
            if (grain.age >= grainLength)
                restartGrain(grain, 0);
            const auto window = .5f - .5f * tables.read(sine, 0, static_cast<float>(grain.age) / grainLength + .25f);
            const auto position = juce::jlimit(0.0, static_cast<double>(grainSource->samples() - 2), grain.position);
            const auto pan = (.5f - static_cast<float>(i) * .5f) * (.65f + .3f * vibrato);
            l += window * (.51f + pan * .47f) * grainSource->read(0, position);
            r += window * (.51f - pan * .47f) * grainSource->read(grainSource->channels() - 1, position);
            grain.position += grain.speed;
            ++grain.age;
        }
    }

    void renderTexture(float& l, float& r, float fundamental, float colour, float motion, float vibrato)
    {
        const auto osc = [this](Wave wave, float p) { return tables.read(wave, band, p); };
        switch (patch->texture)
        {
            case Texture::granular:
            {
                l = r = fundamental * .19f;
                if (grainSource == nullptr)
                    return;
                renderGrains(l, r, vibrato);
                break;
            }
            case Texture::choir:
            {
                const auto vowel = .15f + .52f * colour + .21f * vibrato;
                const auto voiced = [&](float p)
                {
                    const auto closed = osc(vowelRound, p);
                    return closed + (osc(vowelOpen, p) - closed) * vowel;
                };
                const auto centre = .32f * fundamental + .24f * voiced(phase);
                l = centre + .42f * voiced(phaseB);
                r = centre + .42f * voiced(phaseC);
                break;
            }
            case Texture::pulse:
            {
                const auto gate = .16f + .84f * juce::jlimit(0.f, 1.f, .54f + .52f * vibrato);
                const auto content = .52f * fundamental + colour * .45f * osc(pulse, phase);
                const auto offset = tables.read(sine, 0, lfo + .19f);
                l = gate * (content + .26f * osc(saw, phaseB) * (.65f + .35f * offset));
                r = gate * (content + .26f * osc(saw, phaseC) * (.65f - .35f * offset));
                break;
            }
            case Texture::glass:
            {
                const auto index = (.12f + colour * touch * .31f) * fmBandwidth * shimmerEnv;
                const auto core = .49f * osc(sine, phase + index * osc(sine, upper)) + .20f * fundamental;
                const auto ring = (colour * .25f + .09f) * bodyEnv * osc(sine, phaseB) * osc(sine, phaseC);
                l = core + ring * (1.f + .34f * motion * vibrato);
                r = core + ring * (1.f - .34f * motion * vibrato);
                break;
            }
            case Texture::none:
                break;
        }
    }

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
    const StageBank& stageSounds;
    std::atomic<float>& patchIndex;
    std::atomic<float>& expansionIndex;
    std::atomic<float>& octave;
    std::atomic<float>& transpose;
    std::atomic<float>& globalOctave;
    const std::array<int, 16>& channelModulation;
    juce::SmoothedValue<float> modulation;
    float expressionPhase = 0.f;
    const Patch* patch = nullptr;
    const Recording* sample = nullptr;
    const Recording* velocitySample = nullptr;
    float velocityMix = 0.f;
    bool factoryGrand = false, factoryStage = false, paletteRecording = false;
    float filteredL = 0.f, filteredR = 0.f, sampleFilter = 1.f, sampleGain = 1.f;
    float strikeEnv = 1.f, bodyEnv = 1.f, shimmerEnv = 1.f;
    float strikeDecay = 1.f, bodyDecay = 1.f, shimmerDecay = 1.f;
    float analogL = 0.f, analogR = 0.f, paddedL = 0.f, paddedR = 0.f, toneCoefficient = 1.f, fmBandwidth = 1.f;
    juce::ADSR env;
    float hz = 0.f, strength = 0.f, touch = 0.f, bend = 1.f, elapsed = 0.f;
    float phase = 0.f, phaseB = 0.f, phaseC = 0.f, upper = 0.f, lfo = 0.f;
    double samplePos = 0.0, sampleRatio = 0.0, crossfade = 0.0;
    int band = 0;
    float padAirL = 0.f, padAirR = 0.f, padRecordingGain = 1.f;
    const Recording* grainSource = nullptr;
    std::array<Grain, 3> grains {};
    double grainStep = 0.0;
    int grainLength = 1;
    uint32_t noiseSeed = 0;
};

const Tables& tables()
{
    static const Tables shared;
    return shared;
}

struct Mix
{
    int patch = -1;
    float level = 0.f, pan = 0.f;
    int lowNote = 0, highNote = 127;
};

struct WorshipPerformance
{
    const char* name;
    const char* description;
    std::array<Mix, 4> layers;
    float space, size, chorus, echo, warmth;
};

constexpr WorshipPerformance worshipPerformances[] {
#include "WorshipPerformances.inc"
};

void setFactoryParameter(juce::AudioProcessorValueTreeState& parameters, const juce::String& id, float value)
{
    auto* p = parameters.getParameter(id);
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(value));
    p->endChangeGesture();
}
constexpr int factoryPatchIndex(std::string_view name)
{
    for (int i = 0; i < patchCount; ++i)
        if (patches[i].name == name)
            return i;
    return -1;
}

constexpr int worshipPad = factoryPatchIndex("Velvet Prayer Pad Warm");
constexpr int airyPad = factoryPatchIndex("Breath of Dawn Pad Prayer");
constexpr int cello = factoryPatchIndex("Solo Cello Arco Warm");
constexpr int violin = factoryPatchIndex("Solo Violin Arco Silk");
constexpr int studioPiano = factoryPatchIndex("Studio B Grand Warm");
static_assert(worshipPad >= 0 && airyPad >= 0 && cello >= 0 && violin >= 0 && studioPiano >= 0);

constexpr Mix performances[][4] {
    { { 0, .74f, 0.f }, { worshipPad, .30f, 0.f }, { -1, 0, 0 }, { -1, 0, 0 } },
    { { 3, .72f, -.10f }, { 8, .37f, .16f }, { -1, 0, 0 }, { -1, 0, 0 } },
    { { 1, .68f, 0.f }, { 9, .31f, -.16f }, { 14, .29f, .18f }, { -1, 0, 0 } },
    { { 6, .59f, 0.f }, { 12, .39f, -.17f }, { 13, .32f, .19f }, { 16, .21f, 0.f } },
    { { 2, .70f, 0.f }, { 15, .43f, .05f }, { -1, 0, 0 }, { -1, 0, 0 } },
    { { 5, .82f, -.05f }, { 17, .29f, .14f }, { 11, .28f, -.10f }, { -1, 0, 0 } },
    { { 22, .72f, .08f }, { 0, .45f, -.10f }, { 27, .38f, 0.f }, { -1, 0, 0 } },
    { { 25, .65f, .13f }, { 12, .38f, -.18f }, { 14, .37f, .08f }, { -1, 0, 0 } },
    { { 31, .75f, -.06f }, { 32, .36f, .11f }, { 16, .20f, 0.f }, { -1, 0, 0 } },
    { { 30, .76f, 0.f }, { 14, .38f, .07f }, { -1, 0, 0 }, { -1, 0, 0 } },
    { { 29, .78f, -.10f }, { 3, .25f, .12f }, { 9, .31f, 0.f }, { -1, 0, 0 } },
    { { 33, .71f, 0.f }, { 38, .32f, -.16f }, { 42, .30f, .13f }, { -1, 0, 0 } },
    { { 34, .64f, -.12f }, { 36, .44f, .16f }, { 43, .32f, .06f }, { -1, 0, 0 } },
    { { 40, .79f, 0.f }, { 35, .39f, -.12f }, { 12, .26f, .16f }, { -1, 0, 0 } },
    { { 44, .76f, .08f }, { 39, .50f, 0.f }, { 37, .25f, -.15f }, { -1, 0, 0 } },
    { { worshipPad, .82f, 0.f }, { airyPad, .27f, .08f }, { -1, 0, 0 }, { -1, 0, 0 } },
    { { 0, .66f, 0.f }, { worshipPad, .27f, 0.f }, { airyPad, .12f, .14f }, { -1, 0, 0 } },
    { { cello, .69f, -.07f }, { worshipPad, .26f, .05f }, { -1, 0, 0 }, { -1, 0, 0 } },
    { { studioPiano, .64f, 0.f }, { violin, .30f, .15f }, { cello, .24f, -.15f }, { worshipPad, .16f, 0.f } }
};
constexpr int defaultPatches[] { 0, worshipPad, 3, 14, 8, 17, 15, 20 };
}

struct Processor::Layer
{
    Layer(juce::AudioProcessorValueTreeState& params, int n)
        : synth(*params.getRawParameterValue(layerID(n, "lowNote")),
                *params.getRawParameterValue(layerID(n, "highNote"))),
          on(params.getRawParameterValue(layerID(n, "on"))),
          patch(params.getRawParameterValue(layerID(n, "patch"))),
          expansionPatch(params.getRawParameterValue(layerID(n, "expansionPatch"))),
          level(params.getRawParameterValue(layerID(n, "level"))),
          pan(params.getRawParameterValue(layerID(n, "pan"))),
          tone(params.getRawParameterValue(layerID(n, "tone"))),
          octave(params.getRawParameterValue(layerID(n, "octave")))
    {
        auto& transpose = *params.getRawParameterValue("transpose");
        auto& globalOctave = *params.getRawParameterValue("globalOctave");
        for (int i = 0; i < 24; ++i)
            synth.addVoice(new Voice(tables(), grandBank(), stageBank(), *patch, *expansionPatch, *octave, transpose, globalOctave,
                                     synth.modulationValues()));
        synth.addSound(new FactorySound());
    }
    Engine synth;
    juce::CriticalSection importLock;
    juce::File sampleFile;
    int root = 60;
    std::atomic<float>* on;
    std::atomic<float>* patch;
    std::atomic<float>* expansionPatch;
    std::atomic<float>* level;
    std::atomic<float>* pan;
    std::atomic<float>* tone;
    std::atomic<float>* octave;
    juce::SmoothedValue<float> left, right, filter;
    float historyL = 0.f, historyR = 0.f;
    bool enabled = false;
};

const juce::StringArray Processor::performanceNames = []
{
    juce::StringArray names {
        "Grand + Warm Pad", "Velvet Keys", "Sanctuary", "Atmosphere", "Grand Ensemble", "Sunday Soul", "Crystal Grand", "Cathedral Air",
        "FM Motion Stack", "Electric Grand & Strings", "Plucked Keys",
        "Granular Horizon", "Midnight Cinema", "Neon Motion", "Glass in the Dark",
        "Quiet Prayer", "Sanctuary Piano", "Cello Prayer", "Strings in Worship"
    };
    jassert(names.size() == static_cast<int>(std::size(performances)));
    for (const auto& performance : worshipPerformances)
        names.add(performance.name);
    return names;
}();

juce::String Processor::getPerformanceDescription(int index)
{
    const auto worshipIndex = index - static_cast<int>(std::size(performances));
    if (juce::isPositiveAndBelow(worshipIndex, static_cast<int>(std::size(worshipPerformances))))
        return worshipPerformances[worshipIndex].description;

    if (!juce::isPositiveAndBelow(index, static_cast<int>(std::size(performances))))
        return {};

    juce::StringArray names;
    for (const auto& mix : performances[index])
        if (mix.patch >= 0)
            names.add(patches[mix.patch].name);
    return names.joinIntoString(" + ");
}

juce::String layerID(int layer, const char* field)
{
    return "layer" + juce::String(layer + 1) + "_" + field;
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::makeLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    StringArray names, expansion { "Use original sound" };
    for (int i = 0; i < patchCount; ++i)
        (i < legacyPatchCount ? names : expansion).add(patches[i].name);

    for (int i = 0; i < layerCount; ++i)
    {
        const auto label = "Layer " + String(i + 1) + " ";
        layout.add(std::make_unique<AudioParameterBool>(ParameterID { layerID(i, "on"), 1 }, label + "On", i < 2));
        layout.add(std::make_unique<AudioParameterChoice>(ParameterID { layerID(i, "patch"), 1 }, label + "Sound", names, defaultPatches[i]));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID { layerID(i, "level"), 1 }, label + "Level", NormalisableRange<float>(0.f, 1.f, .01f), i == 0 ? .74f : i == 1 ? .30f : .36f));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID { layerID(i, "pan"), 1 }, label + "Pan", NormalisableRange<float>(-1.f, 1.f, .01f), 0.f));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID { layerID(i, "tone"), 1 }, label + "Tone", NormalisableRange<float>(0.f, 1.f, .01f), 1.f));
        layout.add(std::make_unique<AudioParameterInt>(ParameterID { layerID(i, "octave"), 1 }, label + "Octave", -2, 2, 0));
    }
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "master", 1 }, "Output", NormalisableRange<float>(0.f, 1.f, .01f), .78f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "space", 1 }, "Reverb Mix", NormalisableRange<float>(0.f, 1.f, .01f), .24f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "size", 1 }, "Reverb Size", NormalisableRange<float>(0.f, 1.f, .01f), .68f));
    layout.add(std::make_unique<AudioParameterInt>(ParameterID { "transpose", 2 }, "Transpose", -maxTranspose, maxTranspose, 0));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "chorus", 3 }, "Chorus Mix", NormalisableRange<float>(0.f, 1.f, .01f), 0.f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "echo", 3 }, "Delay Mix", NormalisableRange<float>(0.f, 1.f, .01f), 0.f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "warmth", 3 }, "Output Warmth", NormalisableRange<float>(0.f, 1.f, .01f), 0.f));
    layout.add(std::make_unique<AudioParameterInt>(ParameterID { "globalOctave", 4 }, "Global Octave",
                                                   -maxGlobalOctave, maxGlobalOctave, 0));
    for (int i = 0; i < layerCount; ++i)
    {
        const auto label = "Layer " + String(i + 1) + " ";
        layout.add(std::make_unique<AudioParameterChoice>(ParameterID { layerID(i, "expansionPatch"), 5 },
                                                          label + "Worship Sound", expansion, 0));
        layout.add(std::make_unique<AudioParameterInt>(ParameterID { layerID(i, "lowNote"), 5 }, label + "Lowest Note", 0, 127, 0));
        layout.add(std::make_unique<AudioParameterInt>(ParameterID { layerID(i, "highNote"), 5 }, label + "Highest Note", 0, 127, 127));
    }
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
    chorus = parameters.getRawParameterValue("chorus");
    echo = parameters.getRawParameterValue("echo");
    warmth = parameters.getRawParameterValue("warmth");
    formats.registerBasicFormats();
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
    expressionMidi.ensureSize(4096);
    keyboard.reset();
    room.setSampleRate(rate);
    room.reset();
    chorusLine.setSize(2, static_cast<int>(std::ceil(.04 * rate)) + 2);
    delayLine.setSize(2, static_cast<int>(std::ceil(1.6 * rate)) + 2);
    chorusLine.clear();
    delayLine.clear();
    chorusHead = delayHead = 0;
    chorusPhase = 0.f;
    for (auto* control : { &chorusAmount, &echoAmount, &warmthAmount })
        control->reset(rate, .035);
    chorusAmount.setCurrentAndTargetValue(chorus->load() * .42f);
    echoAmount.setCurrentAndTargetValue(echo->load() * .48f);
    warmthAmount.setCurrentAndTargetValue(warmth->load() * .76f);
    delayTime.reset(rate, .25);
    delayTime.setCurrentAndTargetValue(static_cast<float>(rate * .45));
    roomColour = echoColour = {};
    warmthCoefficient = static_cast<float>(1.0 - std::exp(-juce::MathConstants<double>::twoPi * 1800.0 / rate));
    echoCoefficient = static_cast<float>(1.0 - std::exp(-juce::MathConstants<double>::twoPi * 2700.0 / rate));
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
    const auto pitch = panelPitch.exchange(-1);
    const auto mod = panelModulation.exchange(-1);
    const juce::MidiBuffer* playback = &midi;
    if (pitch >= 0 || mod >= 0)
    {
        expressionMidi.clear();
        for (int channel = 1; channel <= 16; ++channel)
        {
            if (pitch >= 0)
                expressionMidi.addEvent(juce::MidiMessage::pitchWheel(channel, pitch), 0);
            if (mod >= 0)
                expressionMidi.addEvent(juce::MidiMessage::controllerEvent(channel, 1, mod), 0);
        }
        expressionMidi.addEvents(midi, 0, count, 0);
        playback = &expressionMidi;
    }

    for (const auto event : *playback)
    {
        const auto message = event.getMessage();
        if (message.isPitchWheel())
            lastPitch.store(message.getPitchWheelValue());
        else if (message.isControllerOfType(1))
            lastModulation.store(message.getControllerValue());
        else if (message.isControllerOfType(121))
        {
            lastPitch.store(8192);
            lastModulation.store(0);
        }
    }

    if (!playback->isEmpty())
        midiActivity.fetch_add(1, std::memory_order_relaxed);
    for (auto& layer : layers)
    {
        const bool on = layer->on->load() > .5f;
        // Keep controller positions current even when a layer is muted.
        if (!on)
            layer->synth.trackExpression(*playback);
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
                layer->synth.renderNextBlock(scratch, *playback, 0, length);
            else
            {
                midiWindow.clear();
                if (on)
                    midiWindow.addEvents(*playback, start, length, -start);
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
    settings.damping = .56f + .18f * warmth->load();
    settings.wetLevel = space->load() * .36f;
    settings.dryLevel = .5f;
    settings.width = .91f;
    room.setParameters(settings);
    auto* left = output.getWritePointer(0);
    auto* right = output.getWritePointer(1);
    processEffects(left, right, count);
    room.processStereo(left, right, count);

    const float volume = master->load();
    float leftPeak = 0.f, rightPeak = 0.f;
    for (int i = 0; i < count; ++i)
    {
        const auto softLimit = [volume](float x)
        {
            x *= volume;
            constexpr float knee = .82f;
            const auto peak = std::abs(x);
            if (peak <= knee)
                return x;
            const auto over = peak - knee;
            return std::copysign(knee + (1.f - knee) * over / (1.f - knee + over), x);
        };
        left[i] = softLimit(left[i]);
        right[i] = softLimit(right[i]);
        leftPeak = juce::jmax(leftPeak, std::abs(left[i]));
        rightPeak = juce::jmax(rightPeak, std::abs(right[i]));
    }
    const auto falloff = std::exp(-static_cast<float>(count) / static_cast<float>(getSampleRate() * .25));
    peaks[0].store(juce::jmax(leftPeak, peaks[0].load() * falloff));
    peaks[1].store(juce::jmax(rightPeak, peaks[1].load() * falloff));
}

void Processor::processEffects(float* left, float* right, int count)
{
    auto bpm = 100.0;
    if (auto* playhead = getPlayHead())
        if (const auto position = playhead->getPosition())
            bpm = position->getBpm().orFallback(bpm);

    if (!std::isfinite(bpm))
        bpm = 100.0;

    const float rate = static_cast<float>(getSampleRate());
    delayTime.setTargetValue(rate * 45.f / juce::jlimit(30.f, 300.f, static_cast<float>(bpm)));
    chorusAmount.setTargetValue(chorus->load() * .42f);
    echoAmount.setTargetValue(echo->load() * .48f);
    warmthAmount.setTargetValue(warmth->load() * .76f);

    const auto read = [](const juce::AudioBuffer<float>& line, int channel, int head, float offset)
    {
        const auto length = line.getNumSamples();
        const auto position = static_cast<float>(head + length) - offset;
        const auto integral = static_cast<int>(position);
        const auto index = integral % length;
        const auto next = (index + 1) % length;
        const auto* samples = line.getReadPointer(channel);
        return samples[index] + (position - integral) * (samples[next] - samples[index]);
    };

    for (int i = 0; i < count; ++i)
    {
        const auto chorusMix = chorusAmount.getNextValue();
        const auto echoMix = echoAmount.getNextValue();
        const auto warmthMix = warmthAmount.getNextValue();
        const auto phase = tables().read(sine, 0, chorusPhase);
        chorusPhase += .32f / rate;
        if (chorusPhase >= 1.f)
            chorusPhase -= 1.f;
        const auto delaySamples = delayTime.getNextValue();
        const std::array<float, 2> echoes { read(delayLine, 0, delayHead, delaySamples),
                                            read(delayLine, 1, delayHead, delaySamples) };
        const std::array<float, 2> chorusTaps { read(chorusLine, 1, chorusHead, rate * (.015f + phase * .0035f)),
                                                read(chorusLine, 0, chorusHead, rate * (.015f - phase * .0035f)) };
        float* output[] { left, right };
        for (int channel = 0; channel < 2; ++channel)
        {
            auto& out = output[channel][i];
            auto& low = roomColour[static_cast<size_t>(channel)];
            auto& feedback = echoColour[static_cast<size_t>(channel)];
            low += warmthCoefficient * (out - low);
            const auto dry = out + warmthMix * (low - out);
            const auto chorused = chorusTaps[static_cast<size_t>(channel)];
            chorusLine.setSample(channel, chorusHead, dry);
            feedback += echoCoefficient * (echoes[static_cast<size_t>(1 - channel)] - feedback);
            delayLine.setSample(channel, delayHead, dry + .35f * feedback);
            out = dry + chorusMix * (chorused - .35f * dry) + echoMix * feedback;
        }
        chorusHead = (chorusHead + 1) % chorusLine.getNumSamples();
        delayHead = (delayHead + 1) % delayLine.getNumSamples();
    }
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
    sound->recording.imported.setSize(juce::jlimit(1, 2, static_cast<int>(reader->numChannels)),
                         static_cast<int>(reader->lengthInSamples));
    if (!reader->read(&sound->recording.imported, 0, sound->recording.samples(), 0, true, true))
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
    auto state = juce::ValueTree::fromXml(*xml);
    const auto addMissingParameter = [&](const juce::String& id, int value)
    {
        if (state.getChildWithProperty("id", id).isValid())
            return;

        juce::ValueTree parameter("PARAM");
        parameter.setProperty("id", id, nullptr);
        parameter.setProperty("value", value, nullptr);
        state.addChild(parameter, -1, nullptr);
    };
    addMissingParameter("transpose", 0);
    addMissingParameter("globalOctave", 0);
    for (int i = 0; i < layerCount; ++i)
    {
        addMissingParameter(layerID(i, "expansionPatch"), 0);
        addMissingParameter(layerID(i, "lowNote"), 0);
        addMissingParameter(layerID(i, "highNote"), 127);
    }
    parameters.replaceState(state);
    for (int i = 0; i < layerCount; ++i)
    {
        const auto path = state.getProperty(layerID(i, "sample")).toString();
        if (path.isEmpty() || !loadSample(i, juce::File(path), static_cast<int>(state.getProperty(layerID(i, "root"), 60))))
            clearSample(i);
    }
}

void Processor::setPanelModulation(int value) noexcept
{
    value = juce::jlimit(0, 127, value);
    lastModulation.store(value);
    panelModulation.store(value);
}

void Processor::setPanelPitch(int value) noexcept
{
    value = juce::jlimit(0, 16383, value);
    lastPitch.store(value);
    panelPitch.store(value);
}

int Processor::getFactoryPatch(int layer) const noexcept
{
    if (!juce::isPositiveAndBelow(layer, layerCount))
        return 0;

    const auto& part = *layers[layer];
    return combinedPatch(*part.patch, *part.expansionPatch);
}

void Processor::setLayerPatch(int layer, int index)
{
    if (index < legacyPatchCount)
        setFactoryParameter(parameters, layerID(layer, "patch"), static_cast<float>(index));
    const auto expansion = index < legacyPatchCount ? 0 : index - legacyPatchCount + 1;
    setFactoryParameter(parameters, layerID(layer, "expansionPatch"), static_cast<float>(expansion));
}

void Processor::selectFactoryPatch(int layer, int index)
{
    if (!juce::isPositiveAndBelow(layer, layerCount) || !juce::isPositiveAndBelow(index, patchCount))
        return;

    clearSample(layer);
    setLayerPatch(layer, index);
    setFactoryParameter(parameters, layerID(layer, "on"), 1.f);
}

void Processor::applyPerformance(int index)
{
    if (!juce::isPositiveAndBelow(index, performanceNames.size()))
        return;

    const int legacyCount = static_cast<int>(std::size(performances));
    const auto* worship = index >= legacyCount ? &worshipPerformances[index - legacyCount] : nullptr;
    const auto* mixLayers = worship != nullptr ? worship->layers.data() : performances[index];
    const auto set = [this](const juce::String& id, float value) { setFactoryParameter(parameters, id, value); };
    for (int i = 0; i < layerCount; ++i)
    {
        const auto mix = i < 4 ? mixLayers[i] : Mix {};
        clearSample(i);
        set(layerID(i, "on"), mix.patch >= 0 ? 1.f : 0.f);
        setLayerPatch(i, mix.patch >= 0 ? mix.patch : defaultPatches[i]);
        set(layerID(i, "level"), mix.patch >= 0 ? mix.level : .36f);
        set(layerID(i, "pan"), mix.pan);
        set(layerID(i, "tone"), 1.f);
        set(layerID(i, "octave"), 0.f);
        set(layerID(i, "lowNote"), static_cast<float>(mix.lowNote));
        set(layerID(i, "highNote"), static_cast<float>(mix.highNote));
    }

    const bool wideSpace = index == 3 || index == 7 || index >= 11;
    const bool legacyWorship = index >= 15;
    set("space", worship != nullptr ? worship->space : wideSpace ? .42f : .24f);
    set("size", worship != nullptr ? worship->size : wideSpace ? .86f : .68f);
    set("chorus", worship != nullptr ? worship->chorus : legacyWorship ? .14f : 0.f);
    set("echo", worship != nullptr ? worship->echo : legacyWorship ? .10f : 0.f);
    set("warmth", worship != nullptr ? worship->warmth : legacyWorship ? .24f : 0.f);
}

}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new bma::Processor();
}
