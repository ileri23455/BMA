#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace bma
{
constexpr int layerCount = 8;
constexpr int maxTranspose = 24;
enum class Tone { piano, tine, reed, pad, strings, synth, organ, bass, bell, texture };
enum class SampleBank { none, wurli, pianet, electricGrand, ensemble };
enum class Texture { none, granular, choir, pulse, glass };
struct Patch
{
    const char* name;
    Tone tone;
    float attack, decay, sustain, release, colour, motion;
    SampleBank bank = SampleBank::none;
    Texture texture = Texture::none;
};

inline constexpr Patch patches[] {
    { "Concert Grand", Tone::piano, .004f, 2.8f, .09f, .27f, .67f, .22f },
    { "Felt Grand", Tone::piano, .008f, 2.2f, .06f, .33f, .24f, .17f },
    { "Bright Stage Grand", Tone::piano, .003f, 2.6f, .12f, .24f, .92f, .30f },
    { "Velvet Tines", Tone::tine, .006f, 2.9f, .19f, .38f, .43f, .27f },
    { "Barking Tines", Tone::tine, .004f, 1.8f, .18f, .27f, .82f, .42f },
    { "Reed Electric", Tone::reed, .005f, 1.9f, .24f, .28f, .61f, .32f, SampleBank::wurli },
    { "Glass FM Keys", Tone::tine, .011f, 2.1f, .43f, .55f, .91f, .60f },
    { "Warm Analog", Tone::pad, .63f, 2.3f, .83f, 2.6f, .37f, .39f },
    { "Juno Haze", Tone::pad, .49f, 1.7f, .79f, 2.1f, .62f, .65f },
    { "Cloud Choir", Tone::pad, 1.20f, 2.6f, .81f, 3.5f, .28f, .47f },
    { "Amber Swell", Tone::pad, 1.65f, 1.8f, .87f, 3.8f, .52f, .33f },
    { "Midnight Air", Tone::pad, 1.13f, 2.1f, .68f, 3.4f, .21f, .74f },
    { "Halo Bloom", Tone::pad, .84f, 2.4f, .77f, 3.1f, .72f, .74f },
    { "Slow Orbit", Tone::pad, 1.80f, 3.2f, .79f, 4.1f, .51f, .88f },
    { "Silk Ensemble", Tone::strings, .15f, .81f, .87f, 1.45f, .43f, .48f, SampleBank::ensemble },
    { "Chamber Strings", Tone::strings, .06f, .67f, .81f, .91f, .72f, .35f, SampleBank::ensemble },
    { "Analog Strings", Tone::strings, .52f, 1.32f, .87f, 2.25f, .70f, .57f },
    { "Poly Brass", Tone::synth, .065f, .51f, .70f, .31f, .74f, .29f },
    { "Voltage Lead", Tone::synth, .013f, .37f, .82f, .24f, .91f, .30f },
    { "Pulse Pluck", Tone::synth, .006f, .29f, .14f, .38f, .68f, .19f },
    { "Sub Foundation", Tone::bass, .013f, .48f, .78f, .18f, .37f, .15f },
    { "Tonewheel", Tone::organ, .012f, .30f, .94f, .13f, .68f, .60f },
    { "Crystal Bells", Tone::bell, .003f, 2.45f, .08f, 1.22f, .62f, .41f },
    { "Golden Chimes", Tone::bell, .005f, 3.30f, .10f, 1.65f, .80f, .73f },
    { "Celeste Air", Tone::bell, .010f, 1.9f, .08f, .88f, .34f, .18f },
    { "Cathedral Bells", Tone::bell, .006f, 4.1f, .13f, 2.45f, .97f, .90f },
    { "Dream Mallets", Tone::bell, .009f, 1.55f, .12f, .71f, .25f, .27f },
    { "Soft Prism", Tone::pad, 1.62f, 2.5f, .82f, 3.2f, .36f, .91f },
    { "Saw Motion", Tone::synth, .16f, .82f, .68f, .77f, .86f, .91f },
    { "Plucked Electric", Tone::tine, .004f, 1.8f, .24f, .34f, .57f, .24f, SampleBank::pianet },
    { "Electric Grand", Tone::piano, .004f, 2.4f, .13f, .27f, .64f, .22f, SampleBank::electricGrand },
    { "FM Stage Tines", Tone::tine, .005f, 3.1f, .27f, .48f, .74f, .50f },
    { "Shimmer Pad", Tone::pad, 1.04f, 3.2f, .82f, 3.7f, .65f, .87f },
    { "Bowed Nebula", Tone::texture, 1.19f, 3.4f, .84f, 4.7f, .52f, .48f, SampleBank::none, Texture::granular },
    { "Reverse Silk", Tone::texture, 2.25f, 3.1f, .82f, 4.2f, .60f, .94f, SampleBank::none, Texture::granular },
    { "Frost Particles", Tone::texture, .39f, 2.1f, .76f, 3.6f, .84f, .68f, SampleBank::none, Texture::granular },
    { "Distant Voices", Tone::texture, 1.18f, 3.3f, .87f, 4.4f, .38f, .32f, SampleBank::none, Texture::choir },
    { "Spectral Choir", Tone::texture, 2.15f, 4.0f, .79f, 5.2f, .83f, .69f, SampleBank::none, Texture::choir },
    { "Amber Choir", Tone::texture, .59f, 2.6f, .86f, 3.2f, .54f, .55f, SampleBank::none, Texture::choir },
    { "Deep Signal", Tone::texture, .30f, 2.1f, .75f, 2.7f, .20f, .31f, SampleBank::none, Texture::pulse },
    { "Neon Pulse", Tone::texture, .046f, 1.4f, .72f, 1.9f, .76f, .76f, SampleBank::none, Texture::pulse },
    { "Night Sequence", Tone::texture, .11f, 1.2f, .82f, 2.2f, .50f, .92f, SampleBank::none, Texture::pulse },
    { "Prism Drops", Tone::texture, .007f, .73f, .10f, 1.7f, .80f, .36f, SampleBank::none, Texture::glass },
    { "Orbital Glass", Tone::texture, .57f, 2.8f, .53f, 3.8f, .64f, .82f, SampleBank::none, Texture::glass },
    { "Shadow Mallets", Tone::texture, .016f, 1.14f, .12f, 2.1f, .30f, .23f, SampleBank::none, Texture::glass }
};
constexpr int patchCount = static_cast<int>(std::size(patches));

juce::String layerID(int layer, const char* field);

class Processor final : public juce::AudioProcessor
{
public:
    Processor();
    ~Processor() override;
    const juce::String getName() const override { return "BMA"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void prepareToPlay(double, int) override;
    void releaseResources() override { scratch.setSize(0, 0); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    bool loadSample(int layer, const juce::File&, int root);
    void clearSample(int layer);
    juce::String sampleName(int layer);
    void applyPerformance(int index);

    juce::AudioProcessorValueTreeState parameters;
    juce::MidiKeyboardState keyboard;
    std::array<std::atomic<float>, 2> peaks { 0.f, 0.f };
    static constexpr int scopeLength = 96;
    std::array<std::atomic<float>, scopeLength> scope {};
    std::atomic<int> scopeHead { 0 };
    std::atomic<unsigned> midiActivity { 0 };
    static const juce::StringArray performanceNames;

private:
    struct Layer;
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    std::array<std::unique_ptr<Layer>, layerCount> layers;
    juce::AudioFormatManager formats;
    juce::AudioBuffer<float> scratch;
    juce::MidiBuffer midiWindow;
    juce::Reverb room;
    std::atomic<float>* master = nullptr;
    std::atomic<float>* space = nullptr;
    std::atomic<float>* size = nullptr;
    int scopeStride = 16, scopeCountdown = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processor)
};
}
