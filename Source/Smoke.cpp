#include "BMA.h"
#include <iostream>

namespace
{
constexpr int rate = 48000;
constexpr int block = 256;

void set(bma::Processor& synth, const juce::String& id, float value)
{
    auto* parameter = synth.parameters.getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}

juce::AudioBuffer<float> play(bma::Processor& synth, float velocity, int frames, int shift = 0, bool held = false)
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
            for (const int note : { 48, 55, 60, 64, 67 })
                midi.addEvent(juce::MidiMessage::noteOn(1, note + shift, velocity), 0);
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
        return 1;

    set(synth, bma::layerID(1, "on"), 1.f);
    const auto layered = play(synth, .9f, rate);
    juce::AudioBuffer<float> addedPad;
    addedPad.makeCopyOf(layered);
    addedPad.addFrom(0, 0, loud, 0, 0, rate, -1.f);
    if (addedPad.getMagnitude(0, rate / 4, rate / 4) < .02f)
        return 2;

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
    juce::MemoryBlock state;
    synth.getStateInformation(state);
    set(synth, "transpose", 0.f);
    bma::Processor restored;
    restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    if (*restored.parameters.getRawParameterValue(bma::layerID(3, "on")) != 1.f
        || *restored.parameters.getRawParameterValue(bma::layerID(2, "patch")) != 13.f
        || *restored.parameters.getRawParameterValue("transpose") != -3.f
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
    juce::AudioBuffer<float> oversized(2, block * 3);
    synth.processBlock(oversized, late);
    const float beforeNote = oversized.getMagnitude(0, block + 32);
    const float afterNote = oversized.getMagnitude(block + 32, block);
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
        set(synth, bma::layerID(0, "patch"), static_cast<float>(patch));
        const auto audition = play(synth, .82f, rate / 2);
        const auto peak = audition.getMagnitude(0, audition.getNumSamples());
        if (!std::isfinite(peak) || peak < .0005f || peak >= 1.f)
        {
            std::cerr << "Unexpected output for " << bma::patches[patch].name << ": " << peak << '\n';
            return 14;
        }
    }

    if (argc >= 2)
    {
        const bool textures = argc >= 3 && juce::String(argv[2]) == "--textures";
        constexpr int excerpt = rate * 8;
        const std::array<int, 4> presets = textures ? std::array<int, 4> { 11, 12, 13, 14 }
                                                     : std::array<int, 4> { 0, 8, 5, 9 };
        juce::AudioBuffer<float> demo(2, excerpt * static_cast<int>(std::size(presets)));
        juce::AudioBuffer<float> audio(2, block);
        const int notes[][5] { { 48, 55, 60, 64, 67 }, { 45, 52, 60, 64, 69 }, { 41, 53, 60, 65, 72 } };
        for (size_t take = 0; take < std::size(presets); ++take)
        {
            synth.applyPerformance(presets[take]);
            synth.prepareToPlay(rate, block);
            juce::MidiBuffer song;
            for (int chord = 0; chord < 3; ++chord)
            {
                const int start = chord * rate * 2;
                for (int voice = 0; voice < 5; ++voice)
                {
                    const int delay = textures ? 34 + 69 * voice : (voice < 2 ? 18 * voice : 90 + 53 * (voice - 2));
                    const int time = start + rate * delay / 1000;
                    const float velocity = .67f + .065f * voice - chord * .06f;
                    song.addEvent(juce::MidiMessage::noteOn(1, notes[chord][voice], velocity), time);
                    song.addEvent(juce::MidiMessage::noteOff(1, notes[chord][voice]), start + rate * 15 / 8);
                }
                if (!textures || take >= 2)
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

        if (argc >= 3 && !textures && juce::String(argv[2]).isNotEmpty())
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

    std::cout << "Velocity, layering, reverb, state recall, MIDI timing, transpose and sample sustain passed.\n";
    return 0;
}
