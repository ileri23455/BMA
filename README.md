# BMA

BMA combines up to eight sounds on one keyboard. The library includes 750 individual sounds and 144 performance presets, from grand and electric pianos to analog pads, strings, synths, bass, organ, and bells.

## Play

Open **Sound Library** to search by name or description and filter by family. Choose a destination layer, then click **Load and enable**. See [the sound guide](SOUNDS.md) for the individual sounds and the new worship and producer performances.

Drag the vertical **PITCH** slider beside the keyboard to bend up or down by two semitones. It returns to center when released. The **MOD** slider controls modulation and stays at the position you set. Double-click **MOD** to reset it. External MIDI pitch bend and CC1 update the sliders and the instrument.

- Use **Octave −/+** to shift all layers up or down by up to two octaves. Click its value to reset. Each layer’s **Oct** setting adds to the global shift.
- Use **Transpose −/+** to shift all layers in semitone steps, up to 24 semitones in either direction. Click its value to reset. New notes use the new pitch and held notes release normally.
- Click a numbered **1–8** button below the mixer to include its layer in the next notes you play. Lit buttons mark active layers. Keys **1–8** toggle layers when the BMA editor has keyboard focus and the host forwards the keystroke.
- Click a layer’s sound name to browse with that layer already selected. Set its level, pan, tone, and octave. The tone slider applies a low-pass filter when below its maximum.
- Open **Performances** and search for a complete layer setup. For example, **Gospel Piano + Prayer Pad** layers a concert grand and a warm pad. **Choir Left / Sunday Grand** gives you a synthesized choir below C4 and a grand on the right. **File → Save performance** writes a reusable `.bma` file. **File → Open performance** reloads it. DAW projects also store the current setup.
- The **Stereo Effects** panel controls reverb mix, room size, chorus, tempo-synced delay, and warmth. Standalone delay uses 100 BPM. The **Master Output** panel controls volume and shows the waveform and stereo output meters.
- Try **Quiet Prayer** for a soft pad that sits behind vocals, **Sanctuary Piano** for concert grand with warm pads, or **Cello Prayer** for recorded cello with a soft cushion. The worship demo plays Quiet Prayer, Sanctuary Piano, solo violin, solo cello, and Strings in Worship in that order.

### Without a DAW

Open the BMA standalone application and click **Audio / MIDI** in the top-right corner. Under **Output**, select your built-in speakers or headphones, or connect your sound card and select it from the list. If the interface isn’t listed, check **Audio device type** first. Under **Active MIDI inputs**, enable your keyboard. The title-bar **Options → Audio/MIDI Settings** menu opens the same settings. Sustain pedal (MIDI CC64), note velocity, and pitch bend are supported. The on-screen keyboard is available for mouse auditioning.

### With a DAW

Select your sound card or built-in output in your DAW’s audio settings. Install the plugin bundle and rescan plugins in your DAW. Add BMA to a software-instrument track, select the MIDI input, and arm or monitor the track.

| Platform | Format | User or system plugin location |
| --- | --- | --- |
| Windows x64 | VST3 | `C:\Program Files\Common Files\VST3` |
| macOS | VST3 | `~/Library/Audio/Plug-Ins/VST3` |
| macOS | AU for Logic and other AU hosts | `~/Library/Audio/Plug-Ins/Components` |

Move the entire `BMA.vst3` or `BMA.component` bundle into the appropriate folder. The macOS application is `BMA.app` and can live in Applications. The Windows application is `BMA.exe`.

### Use your own samples

In a layer, choose **Sample…** and select the source note C3, C4, or C5. BMA maps one WAV, AIFF, or FLAC recording of up to 30 seconds across the keyboard per layer, using note velocity for dynamics. **Restore factory sound** brings back the factory patch for that layer. Save your samples alongside your project and keep them at the same path. Performance files store links to those files.

MaNiFy Essential Patches and Synthage 1.4 are Kontakt libraries. BMA does not load Kontakt instruments. You can import individual audio files if your license allows that use, or run the Kontakt library separately on another track in a DAW. Neither commercial library is bundled with BMA.

### Producer bells

Search the **Bells & Mallets** family for **Night Run Glass Bell**, **808 Pocket Bell**, **Late Night RnB Bell**, and **Gospel Tine Bell**. Try **Concert Tubular Chime** or **Velvet Hand Chime** for a recorded metal strike and tail. The dedicated bells demo plays the four recorded bell registrations followed by the six original synthesized ones.

## Native builds

On Windows install CMake and Visual Studio with Desktop development with C++. On macOS install CMake and Xcode or its command line tools. The first configure downloads the pinned JUCE dependency. All factory audio is included in this project.

```sh
cmake -S . -B build
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

With a single-configuration CMake generator, add `-DCMAKE_BUILD_TYPE=Release` when configuring. Output is written to `build/BMA_artefacts/Release`. For a macOS universal build, configure with `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0`.

The included GitHub Actions workflow builds and packages Windows x64 and macOS universal on their native runners. Push the source to a GitHub repository with Actions enabled, or run **BMA desktop builds** from its Actions tab. The macOS workflow produces development builds without Developer ID signing or notarization.

The smoke test checks velocity, layer mixing, reverb, sample import, state recall, mute, MIDI timing, and a bell performance. The source and workflow are ready for a native build. The Windows and macOS binaries require their respective build environments.

## Sound credits

The Concert Grand and related C5 presets use **Salamander Grand Piano V3** by Alexander Holm, licensed under [Creative Commons Attribution 3.0 Unported](https://creativecommons.org/licenses/by/3.0/). BMA selects 30 recorded pitches and six velocity layers per pitch. The recordings were shortened, faded, resampled, and encoded to Ogg Vorbis. The license text is included in `Sounds/Salamander-LICENSE.txt`. [Source instrument](https://sfzinstruments.github.io/pianos/salamander/)

**Reed Electric**, **Plucked Electric**, and **Electric Grand** use the Wurlitzer EP200, Hohner Pianet T, and Yamaha CP80 recordings by Greg Sullivan, licensed under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). The SFZ mapping by kinwie informed the key and velocity zones. BMA selected or trimmed the takes, applied the mapping’s tuning and gain, and resampled and encoded the recordings to Ogg Vorbis. [Greg Sullivan E-Pianos](https://github.com/sfzinstruments/GregSullivan.E-Pianos)

The flute, piccolo, clarinet, oboe, bassoon, trumpet, French horn, trombone, harp, marimba, cello and violin ensembles, solo violin articulations, and the granular sources use recordings from **VSCO 2 Community Edition** by Versilian Studios, released under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The takes were shortened, resampled, and encoded to Ogg Vorbis. [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE)

The ocarinas, alto recorder, vibraphone, mbira, Studio B Grand, Knight and Yamaha uprights, pipe organs, glockenspiel, tubular bells, hand chimes, and pitched bell-tree hits use **Versilian Community Sample Library** recordings by Versilian Studios and the VCSL contributors, released under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). BMA selected, tuned, trimmed and resampled the recordings, encoded them to Ogg Vorbis, and added sustain loops where appropriate. [VCSL](https://github.com/sgossner/VCSL)

**Solo Cello Arco** and **Solo Cello Pizzicato** use the University of Iowa Electronic Music Studios’ cello recordings from the Musical Instrument Samples project, directed by Lawrence Fritts. BMA selected and tuned the recordings, resampled them, and built sustain loops for the bowed takes. [University of Iowa cello recordings](https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISCello2012.html)

The panel uses Barlow Condensed by Jeremy Tribby under the SIL Open Font License. See the included `BarlowCondensed-OFL.txt`.

The FM tines, bells, synthetic pads, and cinematic textures use BMA’s own synthesis and sound design. The project uses [JUCE 8](https://juce.com/), which has separate licensing terms for redistribution.

© boazysax music
