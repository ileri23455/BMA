#include "BMA.h"
#include <iostream>
#include <string_view>

namespace
{
int findPatch(std::string_view name)
{
    for (int i = 0; i < bma::patchCount; ++i)
        if (bma::patches[i].name == name)
            return i;
    return -1;
}

constexpr int rate = 48000;
constexpr int block = 256;

void set(bma::Processor& synth, const juce::String& id, float value)
{
    auto* parameter = synth.parameters.getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}

juce::AudioBuffer<float> play(bma::Processor& synth, float velocity, int frames, int shift = 0, bool held = false, int cc = -1, int bend = -1)
{
    synth.setRateAndBufferSizeDetails(rate, block);
    synth.prepareToPlay(rate, block);
    juce::AudioBuffer<float> rendered(2, frames);
    juce::AudioBuffer<float> buffer(2, block);
    const int release = held ? frames : frames / 2;
    for (int position = 0; position < frames; position += block)
    {
        juce::MidiBuffer midi;
        if (position == 0)
        {
            if (cc >= 0)
                midi.addEvent(juce::MidiMessage::controllerEvent(1, 1, cc), 0);
            if (bend >= 0)
                midi.addEvent(juce::MidiMessage::pitchWheel(1, bend), 0);
            for (const int note : { 48, 55, 60, 64, 67 })
                midi.addEvent(juce::MidiMessage::noteOn(1, note + shift, velocity), 0);
        }
        if (release >= position && release < position + block)
            for (const int note : { 48, 55, 60, 64, 67 })
                midi.addEvent(juce::MidiMessage::noteOff(1, note + shift), release - position);
        synth.processBlock(buffer, midi);
        for (int channel = 0; channel < 2; ++channel)
            rendered.copyFrom(channel, position, buffer, channel, 0, juce::jmin(block, frames - position));
    }
    return rendered;
}

bool saveWave(const juce::AudioBuffer<float>& audio, const juce::File& file)
{
    juce::WavAudioFormat format;
    auto stream = file.createOutputStream();
    if (stream == nullptr || !stream->setPosition(0) || stream->truncate().failed())
        return false;
    auto writer = format.createWriterFor(stream.release(), rate, 2, 24, {}, 0);
    if (writer == nullptr)
        return false;
    const std::unique_ptr<juce::AudioFormatWriter> owned(writer);
    return owned->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
}
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceRuntime;
    bma::Processor synth;
    set(synth, "space", 0.f);
    set(synth, bma::layerID(1, "on"), 0.f);
    const auto soft = play(synth, .3f, rate);
    const auto loud = play(synth, .9f, rate);
    const float quietPeak = soft.getMagnitude(0, 0, rate);
    const float loudPeak = loud.getMagnitude(0, 0, rate);
    if (quietPeak < .002f || loudPeak <= quietPeak * 2.f || loudPeak >= 1.f)
    {
        std::cerr << "Piano dynamics: soft peak " << quietPeak << ", loud peak " << loudPeak << '\n';
        return 1;
    }

    set(synth, bma::layerID(1, "on"), 1.f);
    const auto layered = play(synth, .9f, rate);
    juce::AudioBuffer<float> addedPad;
    addedPad.makeCopyOf(layered);
    addedPad.addFrom(0, 0, loud, 0, 0, rate, -1.f);
    if (addedPad.getMagnitude(0, rate / 4, rate / 4) < .02f)
    {
        std::cerr << "Layered pad peak " << addedPad.getMagnitude(0, rate / 4, rate / 4) << '\n';
        return 2;
    }

    synth.applyPerformance(3);
    const auto withSpace = play(synth, .8f, rate * 4);
    set(synth, "space", 0.f);
    const auto withoutSpace = play(synth, .8f, rate * 4);
    juce::AudioBuffer<float> difference;
    difference.makeCopyOf(withSpace);
    difference.addFrom(0, 0, withoutSpace, 0, 0, difference.getNumSamples(), -1.f);
    if (difference.getMagnitude(0, rate, rate * 2) < .004f)
        return 3;

    const auto file = juce::File::createTempFile(".wav");
    if (!saveWave(loud, file) || !synth.loadSample(1, file, 60))
        return 4;
    set(synth, "transpose", -3.f);
    set(synth, "globalOctave", 1.f);
    juce::MemoryBlock state;
    synth.getStateInformation(state);
    set(synth, "transpose", 0.f);
    set(synth, "globalOctave", 0.f);
    bma::Processor restored;
    restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    if (*restored.parameters.getRawParameterValue(bma::layerID(3, "on")) != 1.f
        || *restored.parameters.getRawParameterValue(bma::layerID(2, "patch")) != 13.f
        || *restored.parameters.getRawParameterValue("transpose") != -3.f
        || *restored.parameters.getRawParameterValue("globalOctave") != 1.f
        || restored.sampleName(1) != file.getFileNameWithoutExtension())
        return 5;
    restored.clearSample(1);
    file.deleteFile();

    for (int layer = 0; layer < bma::layerCount; ++layer)
        set(restored, bma::layerID(layer, "on"), 0.f);
    if (play(restored, 1.f, rate).getMagnitude(0, rate) != 0.f)
        return 6;

    // Check an input timestamp beyond the host's advertised block size.
    synth.applyPerformance(0);
    synth.prepareToPlay(rate, block);
    juce::MidiBuffer late;
    late.addEvent(juce::MidiMessage::noteOn(1, 60, .8f), block + 32);
    juce::AudioBuffer<float> oversized(2, block * 8);
    synth.processBlock(oversized, late);
    const float beforeNote = oversized.getMagnitude(0, block + 32);
    const float afterNote = oversized.getMagnitude(block + 32, block * 5);
    if (beforeNote != 0.f || afterNote < .001f)
    {
        std::cerr << "Late MIDI event: peak before note " << beforeNote << ", after note " << afterNote << '\n';
        return 7;
    }

    synth.applyPerformance(6);
    const auto bells = play(synth, .73f, rate * 2);
    if (bells.getMagnitude(0, rate) < .02f)
        return 8;

    // Shifted notes must match the same notes played directly and release on the original MIDI keys.
    set(synth, "space", 0.f);
    set(synth, bma::layerID(0, "patch"), 31.f);
    set(synth, bma::layerID(1, "on"), 0.f);
    set(synth, bma::layerID(2, "on"), 0.f);
    for (const int shift : { -7, 7 })
    {
        set(synth, "transpose", static_cast<float>(shift));
        auto transposed = play(synth, .76f, rate * 2);
        set(synth, "transpose", 0.f);
        const auto direct = play(synth, .76f, rate * 2, shift);
        for (int channel = 0; channel < transposed.getNumChannels(); ++channel)
            transposed.addFrom(channel, 0, direct, channel, 0, direct.getNumSamples(), -1.f);
        const auto reference = direct.getMagnitude(0, rate);
        const auto error = transposed.getMagnitude(rate / 10, direct.getNumSamples() - rate / 10);
        if (reference < .02f || error > .0001f)
        {
            std::cerr << "Transpose " << shift << ": reference peak " << reference << ", residual " << error << '\n';
            return 11;
        }
    }

    // A global octave adds to existing per-layer offsets across the whole stack.
    set(synth, bma::layerID(1, "on"), 1.f);
    set(synth, bma::layerID(1, "octave"), -1.f);
    for (const int shift : { -bma::maxGlobalOctave, bma::maxGlobalOctave })
    {
        set(synth, "globalOctave", static_cast<float>(shift));
        auto transposed = play(synth, .76f, rate * 2);
        set(synth, "globalOctave", 0.f);
        const auto direct = play(synth, .76f, rate * 2, shift * 12);
        for (int channel = 0; channel < transposed.getNumChannels(); ++channel)
            transposed.addFrom(channel, 0, direct, channel, 0, direct.getNumSamples(), -1.f);
        const auto error = transposed.getMagnitude(rate / 10, direct.getNumSamples() - rate / 10);
        if (direct.getMagnitude(0, rate) < .02f || error > .0001f)
        {
            std::cerr << "Global octave " << shift << ": residual " << error << '\n';
            return 20;
        }
    }
    set(synth, bma::layerID(1, "on"), 0.f);
    set(synth, bma::layerID(1, "octave"), 0.f);
    set(synth, bma::layerID(0, "patch"), 5.f);
    const auto reedPiano = play(synth, .8f, rate);
    if (reedPiano.getMagnitude(0, rate) < .015f)
        return 12;

    for (const int patch : { 14, 33 })
    {
        set(synth, bma::layerID(0, "patch"), static_cast<float>(patch));
        const auto sustained = play(synth, .85f, rate * 8, 0, true);
        if (sustained.getMagnitude(6 * rate, rate) < .012f)
            return 13;
    }

    for (int patch = 0; patch < bma::patchCount; ++patch)
    {
        synth.selectFactoryPatch(0, patch);
        const auto audition = play(synth, .82f, rate / 2);
        const auto peak = audition.getMagnitude(0, audition.getNumSamples());
        if (!std::isfinite(peak) || peak < .0005f || peak >= 1.f)
        {
            std::cerr << "Unexpected output for " << bma::patches[patch].name << ": " << peak << '\n';
            return 14;
        }
    }

    synth.selectFactoryPatch(0, 49);
    auto flat = play(synth, .82f, rate, 0, true, 0, 8192);
    auto moving = play(synth, .82f, rate, 0, true, 96, 12300);
    if (synth.getModulation() != 96 || synth.getPitch() != 12300)
        return 15;
    flat.addFrom(0, 0, moving, 0, 0, rate, -1.f);
    if (flat.getMagnitude(0, rate / 4, rate / 2) < .02f)
        return 16;
    synth.setPanelModulation(96);
    synth.setPanelPitch(12300);
    const auto panel = play(synth, .82f, rate, 0, true);
    for (int channel = 0; channel < moving.getNumChannels(); ++channel)
        moving.addFrom(channel, 0, panel, channel, 0, rate, -1.f);
    if (moving.getMagnitude(rate / 10, rate / 2) > .0002f)
        return 17;
    synth.setPanelModulation(0);
    synth.setPanelPitch(8192);

    const int soloViolin = findPatch("Solo Violin Arco Direct");
    const int soloCello = findPatch("Solo Cello Arco Warm");
    const int chapelPad = findPatch("Chapel Organ Pad Prayer");
    if (juce::jmin(soloViolin, soloCello, chapelPad) < 0)
        return 18;
    synth.applyPerformance(15);
    const auto prayer = play(synth, .66f, rate * 6);
    if (prayer.getMagnitude(rate, rate) < .012f || prayer.getMagnitude(rate * 4, rate) < .002f)
    {
        std::cerr << "Worship pad sustain or release fell below the expected level.\n";
        return 19;
    }

    const auto& performances = bma::Processor::performanceNames;
    const auto split = performances.indexOf("Choir Left / Sunday Grand");
    const auto newGrand = findPatch("Gospel Concert Grand Stage");
    if (performances.size() != 144 || split < 0 || newGrand < bma::legacyPatchCount
        || synth.parameters.getParameter(bma::layerID(0, "patch"))->getNumSteps() != bma::legacyPatchCount)
        return 21;

    for (int i = 0; i < performances.size(); ++i)
    {
        synth.applyPerformance(i);
        const auto audition = play(synth, .73f, rate);
        const auto peak = audition.getMagnitude(0, audition.getNumSamples());
        if (!std::isfinite(peak) || peak < .001f || peak >= 1.f)
        {
            std::cerr << "Unexpected output for performance " << performances[i] << ": " << peak << '\n';
            return 22;
        }
    }

    synth.applyPerformance(split);
    const auto onlyNote = [&](int note)
    {
        synth.prepareToPlay(rate, block);
        juce::MidiBuffer events;
        events.addEvent(juce::MidiMessage::noteOn(1, note, .73f), 0);
        juce::AudioBuffer<float> audio(2, block * 120);
        synth.processBlock(audio, events);
        return audio.getMagnitude(0, audio.getNumSamples());
    };
    set(synth, bma::layerID(1, "on"), 0.f);
    if (onlyNote(59) != 0.f || onlyNote(60) < .001f)
        return 23;
    synth.applyPerformance(split);
    set(synth, bma::layerID(0, "on"), 0.f);
    if (onlyNote(59) < .001f || onlyNote(60) != 0.f)
        return 24;

    synth.selectFactoryPatch(0, newGrand);
    juce::MemoryBlock worshipState;
    synth.getStateInformation(worshipState);
    restored.setStateInformation(worshipState.getData(), static_cast<int>(worshipState.getSize()));
    if (restored.getFactoryPatch(0) != newGrand
        || *restored.parameters.getRawParameterValue(bma::layerID(0, "lowNote")) != 60.f)
        return 25;

    if (argc >= 2)
    {
        const auto mode = argc >= 3 ? juce::String(argv[2]) : juce::String();
        const bool textures = mode == "--textures";
        const bool voices = mode == "--voices";
        const bool worship = mode == "--worship";
        const bool gospel = mode == "--gospel";
        const bool bells = mode == "--bells";
        const int excerpt = rate * (bells ? 6 : voices ? 5 : worship || gospel ? 12 : 8);
        const std::vector<int> presets = bells ? std::vector<int> {
            findPatch("Concert Tubular Chime Stage"), findPatch("Deep Bronze Tubular Bell Stage"),
            findPatch("Velvet Hand Chime Stage"), findPatch("Gilded Bell Tree Stage"),
            findPatch("Night Run Glass Bell Stage"), findPatch("Pocket Music Box Stage"),
            findPatch("808 Pocket Bell Stage"), findPatch("Late Night RnB Bell Stage"),
            findPatch("Gospel Tine Bell Stage"), findPatch("Cinema Impact Bell Stage") }
            : gospel ? std::vector<int> {
            performances.indexOf("Gospel Piano + Prayer Pad"), performances.indexOf("Gospel EP + Warm Pad"),
            performances.indexOf("Grand + Chamber Strings"), performances.indexOf("Chorus Piano + Surround Pad"), split,
            performances.indexOf("Upright Prayer + Candlelight"), performances.indexOf("Pipe Chapel + Gentle Choir") }
            : worship ? std::vector<int> { 15, 16, soloViolin, soloCello, 18 }
            : voices ? std::vector<int> { 45, 49, 54, 60, 64, 70, 75 }
            : textures ? std::vector<int> { 11, 12, 13, 14 } : std::vector<int> { 0, 8, 5, 9 };
        if (std::any_of(presets.begin(), presets.end(), [](int preset) { return preset < 0; }))
            return 26;
        juce::AudioBuffer<float> demo(2, excerpt * static_cast<int>(std::size(presets)));
        juce::AudioBuffer<float> audio(2, block);
        const int notes[][5] { { 48, 55, 60, 64, 67 }, { 45, 52, 60, 64, 69 }, { 41, 53, 60, 65, 72 } };
        for (size_t take = 0; take < std::size(presets); ++take)
        {
            const bool soloString = worship && (take == 2 || take == 3);
            synth.applyPerformance(voices || soloString || bells ? 0 : presets[take]);
            if (voices || soloString || bells)
            {
                synth.selectFactoryPatch(0, presets[take]);
                set(synth, bma::layerID(0, "level"), .89f);
                set(synth, bma::layerID(1, "on"), 0.f);
                set(synth, "space", bells ? .11f : .24f);
            }
            synth.prepareToPlay(rate, block);
            juce::MidiBuffer song;
            if (soloString)
            {
                constexpr int notesInPhrase[] { 0, 4, 7, 9, 7, 4, 2, 0 };
                constexpr int starts[] { 0, 870, 1730, 3160, 4700, 5910, 6910, 8010 };
                constexpr int lengths[] { 810, 790, 1310, 1400, 1120, 940, 1010, 2050 };
                const auto fundamental = take == 2 ? 67 : 48;
                for (int i = 0; i < 8; ++i)
                {
                    const auto note = fundamental + notesInPhrase[i];
                    song.addEvent(juce::MidiMessage::noteOn(1, note, .60f + .07f * (i % 3)), starts[i] * rate / 1000);
                    song.addEvent(juce::MidiMessage::noteOff(1, note), (starts[i] + lengths[i]) * rate / 1000);
                }
            }
            else if (voices || bells)
            {
                const int phrase[] { 60, 64, 67, 69, 72, 71, 67, 64 };
                const int starts[] { 0, 425, 785, 1200, 1710, 2050, 2430, 3030 };
                const int duration[] { 360, 290, 360, 430, 280, 310, 490, 870 };
                for (int i = 0; i < 8; ++i)
                {
                    const auto force = bells ? .46f + .14f * (i % 4) : .67f + .06f * (i % 4);
                    const int note = phrase[i] + (bells && take == 3 ? 12 : 0);
                    song.addEvent(juce::MidiMessage::noteOn(1, note, force), starts[i] * rate / 1000);
                    song.addEvent(juce::MidiMessage::noteOff(1, note), (starts[i] + duration[i]) * rate / 1000);
                }
            }
            for (int chord = 0; !voices && !soloString && !bells && chord < 3; ++chord)
            {
                const int start = chord * rate * (worship || gospel ? 3 : 2);
                for (int voice = 0; voice < 5; ++voice)
                {
                    const int delay = textures ? 34 + 69 * voice : (voice < 2 ? 18 * voice : 90 + 53 * (voice - 2));
                    const int time = start + rate * delay / 1000;
                    const float velocity = .67f + .065f * voice - chord * .06f;
                    song.addEvent(juce::MidiMessage::noteOn(1, notes[chord][voice], worship || gospel ? velocity * .85f : velocity), time);
                    song.addEvent(juce::MidiMessage::noteOff(1, notes[chord][voice]), start + rate * (worship || gospel ? 22 : 15) / 8);
                }
                if ((!worship || take != 0) && (!textures || take >= 2))
                {
                    constexpr int lead[][3] { { 72, 76, 79 }, { 74, 72, 76 }, { 72, 77, 81 } };
                    const int timings[] { 510, 900, 1320 };
                    for (int j = 0; j < 3; ++j)
                    {
                        const int position = start + rate * timings[j] / 1000;
                        song.addEvent(juce::MidiMessage::noteOn(1, lead[chord][j], .55f + j * .10f), position);
                        song.addEvent(juce::MidiMessage::noteOff(1, lead[chord][j]), position + rate * 7 / 30);
                    }
                }
            }

            const auto offset = static_cast<int>(take) * excerpt;
            for (int position = 0; position < excerpt; position += block)
            {
                juce::MidiBuffer events;
                events.addEvents(song, position, block, -position);
                synth.processBlock(audio, events);
                for (int channel = 0; channel < 2; ++channel)
                    demo.copyFrom(channel, offset + position, audio, channel, 0, juce::jmin(block, excerpt - position));
            }
            demo.applyGainRamp(offset + excerpt - rate / 3, rate / 3, 1.f, 0.f);
        }
        if (!saveWave(demo, juce::File::getCurrentWorkingDirectory().getChildFile(argv[1])))
            return 9;

        if (argc >= 3 && !textures && !voices && !worship && !gospel && !bells && mode.isNotEmpty())
        {
            synth.applyPerformance(6);
            const std::unique_ptr<juce::AudioProcessorEditor> editor(synth.createEditor());
            const auto preview = editor->createComponentSnapshot(editor->getLocalBounds());
            auto stream = juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]).createOutputStream();
            juce::PNGImageFormat png;
            if (stream == nullptr || !stream->setPosition(0) || stream->truncate().failed() || !png.writeImageToStream(preview, *stream))
                return 10;
        }
    }

    std::cout << "Velocity, layering, reverb, state recall, MIDI timing, transpose, global octave, sample sustain, MIDI expression, legacy sound indices, and all worship setups passed.\n";
    return 0;
}
