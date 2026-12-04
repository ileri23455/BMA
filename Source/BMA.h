#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace bma
{
constexpr int layerCount = 8;
constexpr int maxTranspose = 24;
constexpr int maxGlobalOctave = 2;
enum class Tone { piano, tine, reed, pad, strings, synth, organ, bass, bell, texture, wind, brass, pluck, count };
enum class SampleBank {
    none, wurli, pianet, electricGrand, ensemble, ocarina, pocketOcarina, recorder, flute, piccolo,
    clarinet, oboe, bassoon, trumpet, horn, trombone, harp, vibes, marimba, mbira, cello,
    violinSolo, violinSoloPizz, violinSoloTrem, violinSoloSpic, violinPizz, violinTrem, violinSpic,
    celloPizz, celloTrem, celloSolo, celloSoloPizz, studioGrand, knight, yamahaUpright, pipeQuiet, pipeFull, glock, tubularBright, tubularDeep, handChime, bellTree, count
};
enum class Texture { none, granular, choir, pulse, glass };
enum class PadVoice { warm, velvet, air, organ, bowed, choir, glass, drift, fifth, octave, pulse, halo, satin, vowel, ember };
enum class BellVoice { classic, crystal, clockwork, pocket, velour, tines, impact };
struct Patch
{
    const char* name;
    Tone tone;
    float attack, decay, sustain, release, colour, motion;
    SampleBank bank = SampleBank::none;
    Texture texture = Texture::none;
    const char* description = "";
    PadVoice padVoice = PadVoice::warm;
    float warmth = .35f;
    float width = .50f;
    BellVoice bellVoice = BellVoice::classic;
};

inline constexpr Patch patches[] {
    { "Concert Grand", Tone::piano, .004f, 2.8f, .09f, .27f, .67f, .22f, SampleBank::none, Texture::none, "Stereo sampled grand with a clear, balanced attack and natural velocity changes." },
    { "Felt Grand", Tone::piano, .008f, 2.2f, .06f, .33f, .24f, .17f, SampleBank::none, Texture::none, "Quiet sampled grand with softened upper harmonics for slower arrangements." },
    { "Bright Stage Grand", Tone::piano, .003f, 2.6f, .12f, .24f, .92f, .30f, SampleBank::none, Texture::none, "Brighter acoustic grand for lead piano and full-band playing." },
    { "Velvet Tines", Tone::tine, .006f, 2.9f, .19f, .38f, .43f, .27f, SampleBank::none, Texture::none, "Rounded FM electric piano with a warm body and a touch-sensitive strike." },
    { "Barking Tines", Tone::tine, .004f, 1.8f, .18f, .27f, .82f, .42f, SampleBank::none, Texture::none, "Edgier FM tines with extra transient bite when played hard." },
    { "Reed Electric", Tone::reed, .005f, 1.9f, .24f, .28f, .61f, .32f, SampleBank::wurli, Texture::none, "Sampled reed electric piano with a bright attack and several recorded dynamics." },
    { "Glass FM Keys", Tone::tine, .011f, 2.1f, .43f, .55f, .91f, .60f, SampleBank::none, Texture::none, "Glass-edged FM keyboard with a resonant body and stereo tremolo." },
    { "Warm Analog", Tone::pad, .63f, 2.3f, .83f, 2.6f, .37f, .39f, SampleBank::none, Texture::none, "Soft, detuned analog-style pad with a slow attack.", PadVoice::warm, 0.53f, 0.59f },
    { "Juno Haze", Tone::pad, .49f, 1.7f, .79f, 2.1f, .62f, .65f, SampleBank::none, Texture::none, "Moving analog-style pad with gently pulsing width.", PadVoice::velvet, 0.49f, 0.85f },
    { "Cloud Choir", Tone::pad, 1.20f, 2.6f, .81f, 3.5f, .28f, .47f, SampleBank::none, Texture::none, "Rounded analog wash with voiced upper harmonics and a long fade.", PadVoice::choir, 0.66f, 0.72f },
    { "Amber Swell", Tone::pad, 1.65f, 1.8f, .87f, 3.8f, .52f, .33f, SampleBank::none, Texture::none, "Warm, slow pad that swells into held chords.", PadVoice::octave, 0.64f, 0.70f },
    { "Midnight Air", Tone::pad, 1.13f, 2.1f, .68f, 3.4f, .21f, .74f, SampleBank::none, Texture::none, "Dark airy pad for subtle background layers.", PadVoice::air, 0.76f, 0.80f },
    { "Halo Bloom", Tone::pad, .84f, 2.4f, .77f, 3.1f, .72f, .74f, SampleBank::none, Texture::none, "Open, bright stereo pad with a gradual bloom.", PadVoice::halo, 0.49f, 0.83f },
    { "Slow Orbit", Tone::pad, 1.80f, 3.2f, .79f, 4.1f, .51f, .88f, SampleBank::none, Texture::none, "Wide, slowly changing harmonic bed.", PadVoice::drift, 0.59f, 0.87f },
    { "Silk Ensemble", Tone::strings, .15f, .81f, .87f, 1.45f, .43f, .48f, SampleBank::ensemble, Texture::none, "Sampled violin section with a softened, lyrical onset." },
    { "Chamber Strings", Tone::strings, .06f, .67f, .81f, .91f, .72f, .35f, SampleBank::ensemble, Texture::none, "Recorded ensemble with a quicker entrance and shorter release." },
    { "Analog Strings", Tone::strings, .52f, 1.32f, .87f, 2.25f, .70f, .57f, SampleBank::none, Texture::none, "Synthetic detuned strings with a warm sustained sound." },
    { "Poly Brass", Tone::synth, .065f, .51f, .70f, .31f, .74f, .29f, SampleBank::none, Texture::none, "Velocity-responsive polyphonic synth brass for stabs and chords." },
    { "Voltage Lead", Tone::synth, .013f, .37f, .82f, .24f, .91f, .30f, SampleBank::none, Texture::none, "Firm synth lead with a bright attack." },
    { "Pulse Pluck", Tone::synth, .006f, .29f, .14f, .38f, .68f, .19f, SampleBank::none, Texture::none, "Short pulse synth pluck with a soft trailing tail." },
    { "Sub Foundation", Tone::bass, .013f, .48f, .78f, .18f, .37f, .15f, SampleBank::none, Texture::none, "Deep synth bass that supports pads and chords." },
    { "Tonewheel", Tone::organ, .012f, .30f, .94f, .13f, .68f, .60f, SampleBank::none, Texture::none, "Drawbar-style synth organ with gentle stereo motion." },
    { "Crystal Bells", Tone::bell, .003f, 2.45f, .08f, 1.22f, .62f, .41f, SampleBank::none, Texture::none, "Clear FM bell with an inharmonic sparkle over its fundamental." },
    { "Golden Chimes", Tone::bell, .005f, 3.30f, .10f, 1.65f, .80f, .73f, SampleBank::none, Texture::none, "Warm, longer-ringing chimes with a bright first strike." },
    { "Celeste Air", Tone::bell, .010f, 1.9f, .08f, .88f, .34f, .18f, SampleBank::none, Texture::none, "Delicate pitched mallet-like tone with a short, airy release." },
    { "Cathedral Bells", Tone::bell, .006f, 4.1f, .13f, 2.45f, .97f, .90f, SampleBank::none, Texture::none, "Deep, long FM bells for cinematic accents." },
    { "Dream Mallets", Tone::bell, .009f, 1.55f, .12f, .71f, .25f, .27f, SampleBank::none, Texture::none, "Soft pitched strike with muted harmonics." },
    { "Soft Prism", Tone::pad, 1.62f, 2.5f, .82f, 3.2f, .36f, .91f, SampleBank::none, Texture::none, "Airy, wide pad with a slow fade into the note.", PadVoice::glass, 0.68f, 0.84f },
    { "Saw Motion", Tone::synth, .16f, .82f, .68f, .77f, .86f, .91f, SampleBank::none, Texture::none, "Detuned saw synth with slowly changing stereo width." },
    { "Plucked Electric", Tone::tine, .004f, 1.8f, .24f, .34f, .57f, .24f, SampleBank::pianet, Texture::none, "Sampled Pianet with a woody pluck and natural key dynamics." },
    { "Electric Grand", Tone::piano, .004f, 2.4f, .13f, .27f, .64f, .22f, SampleBank::electricGrand, Texture::none, "Recorded CP80 electric grand with a distinctive bright string attack." },
    { "FM Stage Tines", Tone::tine, .005f, 3.1f, .27f, .48f, .74f, .50f, SampleBank::none, Texture::none, "Expressive, layered FM tines with a firm carrier underneath." },
    { "Shimmer Pad", Tone::pad, 1.04f, 3.2f, .82f, 3.7f, .65f, .87f, SampleBank::none, Texture::none, "Bright moving pad for doubled keys and upper chords." },
    { "Bowed Nebula", Tone::texture, 1.19f, 3.4f, .84f, 4.7f, .52f, .48f, SampleBank::none, Texture::granular, "Blooming granular clouds made from bowed strings." },
    { "Reverse Silk", Tone::texture, 2.25f, 3.1f, .82f, 4.2f, .60f, .94f, SampleBank::none, Texture::granular, "Reverse-moving grains with a slow onset and long tail." },
    { "Frost Particles", Tone::texture, .39f, 2.1f, .76f, 3.6f, .84f, .68f, SampleBank::none, Texture::granular, "Short, bright violin grains and a stable pitched bed." },
    { "Distant Voices", Tone::texture, 1.18f, 3.3f, .87f, 4.4f, .38f, .32f, SampleBank::none, Texture::choir, "Soft evolving vowel texture for spacious harmony." },
    { "Spectral Choir", Tone::texture, 2.15f, 4.0f, .79f, 5.2f, .83f, .69f, SampleBank::none, Texture::choir, "Bright spectral vowel pad with gradual movement." },
    { "Amber Choir", Tone::texture, .59f, 2.6f, .86f, 3.2f, .54f, .55f, SampleBank::none, Texture::choir, "Warm layered vowel oscillators with a gentle attack." },
    { "Deep Signal", Tone::texture, .30f, 2.1f, .75f, 2.7f, .20f, .31f, SampleBank::none, Texture::pulse, "Dark pulse texture for bass and understated motion." },
    { "Neon Pulse", Tone::texture, .046f, 1.4f, .72f, 1.9f, .76f, .76f, SampleBank::none, Texture::pulse, "Bright, quick pulses for moving lead chords." },
    { "Night Sequence", Tone::texture, .11f, 1.2f, .82f, 2.2f, .50f, .92f, SampleBank::none, Texture::pulse, "Pulsing texture with a softer attack and wider stereo offsets." },
    { "Prism Drops", Tone::texture, .007f, .73f, .10f, 1.7f, .80f, .36f, SampleBank::none, Texture::glass, "Short glassy pluck with a ringing FM release." },
    { "Orbital Glass", Tone::texture, .57f, 2.8f, .53f, 3.8f, .64f, .82f, SampleBank::none, Texture::glass, "Sustained glass texture with a slow shimmer." },
    { "Shadow Mallets", Tone::texture, .016f, 1.14f, .12f, 2.1f, .30f, .23f, SampleBank::none, Texture::glass, "Darker mallet-like FM strikes with a short tonal body." },
    { "Concert Ocarina", Tone::wind, .008f, 1.9f, .94f, .33f, .62f, .18f, SampleBank::ocarina, Texture::none, "Warm ceramic flute tone with a rounded breath attack." },
    { "Pocket Ocarina", Tone::wind, .006f, 1.8f, .89f, .24f, .74f, .28f, SampleBank::pocketOcarina, Texture::none, "Higher, tighter ceramic tone for folk melodies." },
    { "Breath Ocarina", Tone::wind, .078f, 2.1f, .88f, .57f, .47f, .70f, SampleBank::ocarina, Texture::none, "Softer entrance and more movement in held notes." },
    { "Dream Ocarina", Tone::wind, .22f, 2.6f, .88f, 1.52f, .38f, .54f, SampleBank::ocarina, Texture::none, "Slow-blooming ocarina for gentle ambient layers." },
    { "Concert Flute", Tone::wind, .015f, 2.1f, .94f, .38f, .70f, .24f, SampleBank::flute, Texture::none, "Recorded concert flute with natural vibrato and a clear attack." },
    { "Air Flute", Tone::wind, .09f, 2.4f, .94f, .65f, .48f, .72f, SampleBank::flute, Texture::none, "Feathered entrance and a softer top end." },
    { "Silver Flute", Tone::wind, .006f, 1.68f, .93f, .29f, .94f, .35f, SampleBank::flute, Texture::none, "Bright flute attack for upper-register melodies." },
    { "Alto Recorder", Tone::wind, .012f, 2.2f, .92f, .35f, .60f, .29f, SampleBank::recorder, Texture::none, "Recorded wooden alto recorder with a hollow, focused tone." },
    { "Orchestral Piccolo", Tone::wind, .009f, 1.6f, .90f, .24f, .86f, .27f, SampleBank::piccolo, Texture::none, "Bright upper winds for octave doublings and flourishes." },
    { "Concert Clarinet", Tone::wind, .028f, 2.1f, .95f, .35f, .66f, .28f, SampleBank::clarinet, Texture::none, "Recorded clarinet with a warm low register and clear upper notes." },
    { "Velvet Clarinet", Tone::wind, .12f, 2.3f, .91f, .67f, .33f, .42f, SampleBank::clarinet, Texture::none, "Rounded clarinet with a gentle onset for lyrical phrases." },
    { "Chamber Oboe", Tone::wind, .026f, 1.9f, .94f, .33f, .78f, .26f, SampleBank::oboe, Texture::none, "Nasal double-reed color that carries through a chord." },
    { "Low Bassoon", Tone::wind, .032f, 2.4f, .94f, .42f, .52f, .33f, SampleBank::bassoon, Texture::none, "Woody bassoon resonance for lower melodic lines." },
    { "Soft Bassoon", Tone::wind, .11f, 2.16f, .90f, .73f, .30f, .57f, SampleBank::bassoon, Texture::none, "Darker low woodwind with an unhurried attack." },
    { "Studio Trumpet", Tone::brass, .009f, 1.7f, .93f, .28f, .84f, .29f, SampleBank::trumpet, Texture::none, "Recorded trumpet with a clear, bright lead attack." },
    { "Velvet Horn", Tone::brass, .065f, 2.6f, .94f, .58f, .47f, .36f, SampleBank::horn, Texture::none, "Warm French horn with a rounded entrance." },
    { "Stage Trombone", Tone::brass, .018f, 1.84f, .93f, .32f, .78f, .34f, SampleBank::trombone, Texture::none, "Recorded tenor trombone with a firm low-mid register." },
    { "Golden Trumpet", Tone::brass, .055f, 2.35f, .90f, .71f, .55f, .49f, SampleBank::trumpet, Texture::none, "Softer brass edge with a longer, lyrical release." },
    { "Slow Horn Swell", Tone::brass, .82f, 2.8f, .95f, 1.2f, .63f, .38f, SampleBank::horn, Texture::none, "Orchestral horn that blooms under sustained chords." },
    { "Concert Harp", Tone::pluck, .004f, 2.8f, .88f, .69f, .74f, .14f, SampleBank::harp, Texture::none, "Recorded harp with a distinct pluck and natural ringing strings." },
    { "Soft Harp", Tone::pluck, .025f, 3.0f, .90f, 1.22f, .42f, .18f, SampleBank::harp, Texture::none, "Softer harp onset with a longer release for rolled chords." },
    { "Vibraphone", Tone::bell, .006f, 2.3f, .87f, .91f, .72f, .56f, SampleBank::vibes, Texture::none, "Recorded soft-mallet bars with stereo tremolo." },
    { "Marimba", Tone::bell, .003f, 1.18f, .72f, .33f, .68f, .16f, SampleBank::marimba, Texture::none, "Recorded wooden bars with a short, defined attack." },
    { "Thumb Piano", Tone::pluck, .004f, 1.48f, .78f, .47f, .70f, .12f, SampleBank::mbira, Texture::none, "Recorded mbira tines with a woody pluck and metallic overtones." },
    { "FM Glass Pluck", Tone::texture, .003f, .39f, .09f, 1.03f, .86f, .45f, SampleBank::none, Texture::glass, "Bright struck-glass FM with a short body and stereo shimmer." },
    { "Studio EP200", Tone::reed, .003f, 1.9f, .24f, .31f, .78f, .40f, SampleBank::wurli, Texture::none, "Recorded reed EP with a direct attack and stronger bark at high velocity." },
    { "Soft Reed EP", Tone::reed, .014f, 2.42f, .27f, .54f, .31f, .26f, SampleBank::wurli, Texture::none, "Mellow recorded electric piano for low-velocity ballads." },
    { "Tremolo Pianet", Tone::tine, .003f, 1.45f, .21f, .49f, .59f, .82f, SampleBank::pianet, Texture::none, "Recorded plucked electric piano with pronounced stereo tremolo." },
    { "DX Stage EP", Tone::tine, .003f, 2.4f, .25f, .34f, .83f, .66f, SampleBank::none, Texture::none, "Bright FM tines with a velocity-driven transient." },
    { "Fusion FM Keys", Tone::tine, .009f, 3.0f, .40f, .65f, .50f, .92f, SampleBank::none, Texture::none, "Warm FM body and slower stereo motion for chord voicings." },
    { "Twin Saw Lead", Tone::synth, .007f, .46f, .88f, .28f, .87f, .79f, SampleBank::none, Texture::none, "Wide detuned saws for strong melodic lines." },
    { "Liquid Pulse Lead", Tone::synth, .032f, .53f, .78f, .62f, .51f, .86f, SampleBank::none, Texture::none, "Rounded pulse tone with slow stereo movement." },
    { "Stereo Poly Brass", Tone::synth, .09f, .75f, .73f, .51f, .89f, .62f, SampleBank::none, Texture::none, "Bright velocity-shaped synth brass for stabs." },
    { "Silicon Lead", Tone::synth, .004f, .34f, .75f, .20f, .97f, .20f, SampleBank::none, Texture::none, "Fast, bright synth attack for runs and accents." },
    { "Short Circuit Pluck", Tone::synth, .002f, .18f, .04f, .29f, .83f, .48f, SampleBank::none, Texture::none, "A hard electronic pluck with a short, percussive decay." },
    { "Sweeping Poly", Tone::synth, .41f, 1.25f, .78f, .93f, .69f, .96f, SampleBank::none, Texture::none, "A rising detuned poly synth with tails between chords." },
    { "Soft Tape Pad", Tone::pad, 1.05f, 3.0f, .83f, 3.6f, .23f, .55f, SampleBank::none, Texture::none, "A dark, gently drifting pad for layering behind keys." },
    { "Warm Poly Pad", Tone::pad, .47f, 2.1f, .87f, 2.6f, .56f, .27f, SampleBank::none, Texture::none, "Classic warm saw body with a restrained stereo spread.", PadVoice::velvet, 0.69f, 0.66f },
    { "Sanctuary Swell", Tone::pad, 2.4f, 3.1f, .88f, 4.7f, .44f, .47f, SampleBank::none, Texture::none, "Very slow chord swells with a soft trailing tail." },
    { "Icefield Pad", Tone::pad, .98f, 2.73f, .77f, 4.5f, .87f, .79f, SampleBank::none, Texture::none, "Shimmering harmonics and wide motion in the upper register." },
    { "Midnight Granules", Tone::texture, 1.46f, 3.8f, .79f, 4.7f, .32f, .93f, SampleBank::none, Texture::granular, "Reverse violin grains over a dark pitched bed." },
    { "Choir Drone", Tone::texture, 2.4f, 3.9f, .88f, 5.3f, .41f, .42f, SampleBank::none, Texture::choir, "Low, evolving vowel texture for sustained notes." },
    { "Prism Movement", Tone::texture, .29f, 1.9f, .80f, 2.9f, .80f, .71f, SampleBank::none, Texture::pulse, "Pulsing stereo color for moving held chords." },
    { "Sunken Glass", Tone::texture, .73f, 2.8f, .50f, 3.3f, .27f, .67f, SampleBank::none, Texture::glass, "Dark glass resonances that bloom gradually." },
    { "Slow Bowed Ensemble", Tone::strings, .66f, 2.5f, .94f, 2.0f, .42f, .35f, SampleBank::ensemble, Texture::none, "Recorded violin section with a deliberately slow entrance." },
    { "Film Strings", Tone::strings, .21f, 2.3f, .93f, 1.75f, .72f, .48f, SampleBank::ensemble, Texture::none, "Wide, clear bowed ensemble for chord layers." },
    { "Chamber Cello", Tone::strings, .041f, 2.3f, .95f, .75f, .68f, .26f, SampleBank::cello, Texture::none, "Recorded cello section with a centered lower register." },
    { "Warm Cello", Tone::strings, .23f, 2.4f, .92f, 1.15f, .39f, .41f, SampleBank::cello, Texture::none, "Softened cello section for slow melodic phrases." },
    { "Round Sub Bass", Tone::bass, .015f, .4f, .85f, .23f, .20f, .20f, SampleBank::none, Texture::none, "Rounded low fundamental with a small harmonic edge." },
    { "Resonant Synth Bass", Tone::bass, .005f, .34f, .74f, .18f, .81f, .45f, SampleBank::none, Texture::none, "A brighter harmonic bass with a focused attack." },
    { "Plucked FM Bass", Tone::tine, .003f, .29f, .12f, .17f, .81f, .21f, SampleBank::none, Texture::none, "Short FM envelope and bright initial harmonics for bass lines." },
    { "Soft Drawbars", Tone::organ, .028f, .45f, .95f, .20f, .41f, .29f, SampleBank::none, Texture::none, "A round organ with slower stereo motion." },
    { "Bright Stereo Organ", Tone::organ, .008f, .29f, .94f, .18f, .86f, .88f, SampleBank::none, Texture::none, "Bright organ with faster stereo movement." },
    { "Intimate Grand", Tone::piano, .010f, 2.2f, .10f, .46f, .18f, .21f, SampleBank::none, Texture::none, "Recorded grand with a soft low-velocity focus." },
    { "Stage Pop Grand", Tone::piano, .004f, 2.5f, .14f, .30f, .97f, .29f, SampleBank::none, Texture::none, "Brighter sampled grand for playing through a full arrangement." },
#include "FactoryExpansion.inc"
#include "WorshipPresets.inc"
};
constexpr int patchCount = static_cast<int>(std::size(patches));
constexpr int legacyPatchCount = 500;
static_assert(patchCount == 750);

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
    void selectFactoryPatch(int layer, int index);
    int getFactoryPatch(int layer) const noexcept;
    static juce::String getPerformanceDescription(int index);
    void setPanelModulation(int value) noexcept;
    void setPanelPitch(int value) noexcept;
    int getModulation() const noexcept { return lastModulation.load(); }
    int getPitch() const noexcept { return lastPitch.load(); }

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
    void setLayerPatch(int layer, int index);
    std::array<std::unique_ptr<Layer>, layerCount> layers;
    juce::AudioFormatManager formats;
    juce::AudioBuffer<float> scratch;
    juce::MidiBuffer midiWindow, expressionMidi;
    std::atomic<int> panelModulation { -1 }, panelPitch { -1 };
    std::atomic<int> lastModulation { 0 }, lastPitch { 8192 };
    void processEffects(float* left, float* right, int count);
    juce::Reverb room;
    juce::AudioBuffer<float> chorusLine, delayLine;
    juce::SmoothedValue<float> chorusAmount, echoAmount, warmthAmount, delayTime;
    std::array<float, 2> roomColour {}, echoColour {};
    int chorusHead = 0, delayHead = 0;
    float chorusPhase = 0.f;
    float warmthCoefficient = 0.f, echoCoefficient = 0.f;
    std::atomic<float>* chorus = nullptr;
    std::atomic<float>* echo = nullptr;
    std::atomic<float>* warmth = nullptr;
    std::atomic<float>* master = nullptr;
    std::atomic<float>* space = nullptr;
    std::atomic<float>* size = nullptr;
    int scopeStride = 16, scopeCountdown = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processor)
};
}
