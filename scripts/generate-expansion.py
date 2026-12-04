"""Generate the factory sound and performance catalogues and their guide."""

from pathlib import Path
import re

import worship_catalogue

project = Path(__file__).resolve().parents[1]

# Name, oscillator or recording source, and its common musical use.
pads = [
    ('Velvet Prayer', 'warm', 'Rounded triangle and soft-octave wash'),
    ('Sanctuary Felt', 'velvet', 'Felt-like filtered stereo ensemble'),
    ('Breath of Dawn', 'air', 'Airy upper harmonics behind a soft fundamental'),
    ('Chapel Organ', 'organ', 'Smooth organ partials with a slow fade'),
    ('Bowed Cloud', 'bowed', 'Shaded saw body with a restrained bowed edge'),
    ('Quiet Choir', 'choir', 'Soft open and closed vowel blend'),
    ('Silken Glass', 'glass', 'Muted glass tones above a round stereo body'),
    ('Warm Horizon', 'drift', 'Slowly drifting, dark analog layers'),
    ('Open Fifths', 'fifth', 'Open fifth above a soft moving chord bed'),
    ('Octave Shelter', 'octave', 'Gentle octave color kept behind the main note'),
    ('Hushed Pulse', 'pulse', 'Filtered pulse-width motion with a softened attack'),
    ('Hollow Halo', 'halo', 'Light harmonic halo with no sharp strike'),
]

strings = [
    ('Solo Violin Arco', 'violinSolo', 'Recorded solo violin with vibrato', False),
    ('Solo Violin Pizzicato', 'violinSoloPizz', 'Recorded plucked solo violin', True),
    ('Solo Violin Tremolo', 'violinSoloTrem', 'Recorded repeated-bow solo violin', False),
    ('Solo Violin Spiccato', 'violinSoloSpic', 'Recorded short bouncing solo violin bow', True),
    ('Violin Section Arco', 'ensemble', 'Recorded violin ensemble sustain', False),
    ('Violin Section Pizzicato', 'violinPizz', 'Recorded plucked violin ensemble', True),
    ('Violin Section Tremolo', 'violinTrem', 'Recorded trembling violin ensemble', False),
    ('Violin Section Spiccato', 'violinSpic', 'Recorded short violin ensemble strokes', True),
    ('Solo Cello Arco', 'celloSolo', 'Recorded solo cello played with a bow', False),
    ('Solo Cello Pizzicato', 'celloSoloPizz', 'Recorded solo cello plucks', True),
    ('Cello Section Arco', 'cello', 'Recorded ensemble cello sustain', False),
    ('Cello Section Pizzicato', 'celloPizz', 'Recorded group cello plucks', True),
    ('Cello Section Tremolo', 'celloTrem', 'Recorded repeated-bow cello section', False),
]

keys = [
    ('Yamaha C5 Grand', 'piano', 'none', 'Six recorded dynamics across an acoustic Yamaha C5 grand'),
    ('Studio B Grand', 'piano', 'studioGrand', 'Recorded Steinway B grand with a direct stereo perspective'),
    ('Felt C5 Grand', 'piano', 'none', 'Softened recorded Yamaha C5 with rounded hammer noise'),
    ('CP Electric Grand', 'piano', 'electricGrand', 'Recorded electric grand with a firm bridge attack'),
    ('Reed Stage Piano', 'reed', 'wurli', 'Recorded reed electric piano that barks at high velocity'),
    ('Pianet Tines', 'tine', 'pianet', 'Recorded plucked electric piano with a compact woody attack'),
    ('Warm FM Tines', 'tine', 'none', 'Soft dynamic FM tine synthesis'),
    ('Dyno FM Tines', 'tine', 'none', 'Brighter FM transient on accented notes'),
    ('Drawbar Soul', 'organ', 'none', 'Drawbar-style harmonics and stereo movement'),
    ('Celeste Keys', 'bell', 'none', 'Soft metallic keys with a clear pitched center'),
]

synths = [
    ('Round Poly', 'synth', 'none', 'Warm polyphonic saw body with a restrained pulse side'),
    ('Motion Lead', 'synth', 'none', 'Detuned lead oscillators with stereo movement'),
    ('Soft Harmonic Lead', 'synth', 'none', 'Bright harmonics over a softer pitched lead'),
    ('Gospel Poly Brass', 'synth', 'none', 'Velocity-shaped synth brass for stabs and chords'),
    ('Firm Sub Bass', 'bass', 'none', 'Round low fundamental with controlled upper harmonics'),
    ('Pulse Bass', 'bass', 'none', 'More overtone bite on the bass transient'),
    ('Short FM Pluck', 'tine', 'none', 'Brief FM strike for rhythmic accents'),
    ('Moving Pulse', 'texture', 'pulse', 'Evolving stereo pulse for held chords'),
    ('Crystal Lead', 'texture', 'glass', 'Glassy FM partials around a sustained carrier'),
]

textures = [
    ('Bowed Atmosphere', 'texture', 'none', 'granular', 'Violin grains around a soft pitched center'),
    ('Choir Atmosphere', 'texture', 'none', 'choir', 'Morphing vowel textures for sustained chords'),
    ('Prism Mallets', 'texture', 'none', 'glass', 'Soft glass resonances and rolling decay'),
    ('Vibraphone Air', 'bell', 'vibes', 'none', 'Recorded vibraphone with gentle stereo motion'),
    ('Harp Motion', 'pluck', 'harp', 'none', 'Recorded harp plucks with a natural string decay'),
    ('Breath Flute', 'wind', 'flute', 'none', 'Recorded flute with lyrical vibrato'),
]

# Profile label, onset, release, cutoff character, drift, darkening, stereo width, performance note.
profiles = [
    ('Direct', .018, .27, .73, .24, .12, .38, 'Firm onset and an intimate tail for exposed playing.'),
    ('Warm', .083, .65, .42, .25, .48, .47, 'Gentler upper harmonics for layering behind keys.'),
    ('Silk', .24, 1.10, .31, .45, .68, .58, 'Soft edges and a longer release for connected phrasing.'),
    ('Wide', .11, .83, .57, .54, .38, .92, 'Broader stereo spread for wide chord voicings.'),
    ('Prayer', .58, 1.75, .24, .32, .78, .65, 'Slow, subdued phrasing for quiet sections.'),
    ('Bloom', .35, 2.45, .48, .66, .55, .81, 'Extended fade and room for overlapping notes.'),
    ('Bright', .027, .39, .87, .43, .18, .52, 'Clearer high harmonics to sit above a full band.'),
    ('Floating', .76, 3.15, .41, .81, .61, .94, 'Long, moving tail for sparse arrangements.'),
]

def entry(name, tone, controls, bank, texture, detail, pad='warm', depth=.0, width=.5, bell='classic'):
    numeric = ', '.join(f'{x:.3f}f' for x in controls)
    bell_mode = f', BellVoice::{bell}' if bell != 'classic' else ''
    return (f'    {{ "{name}", Tone::{tone}, {numeric}, SampleBank::{bank}, Texture::{texture}, '
            f'"{detail}", PadVoice::{pad}, {depth:.3f}f, {width:.3f}f{bell_mode} }},')

entries = []
for i, (name, voice, detail) in enumerate(pads):
    for flavor, attack, release, color, drift, dark, width, use in profiles:
        entries.append(entry(f'{name} Pad {flavor}', 'pad',
                             (.39 + attack * 1.95 + i * .023, 3.3, .92, 1.65 + release * 1.07, color, drift),
                             'none', 'none', f'{detail}. {use}', voice, dark, width))

for i, (name, bank, detail, short) in enumerate(strings):
    for flavor, attack, release, color, drift, dark, width, use in profiles:
        onset = min(.016, attack * .03) if short else attack * .71
        tail = min(.69, .14 + release * .18) if short else release * .69 + .16
        entries.append(entry(f'{name} {flavor}', 'strings', (onset, 2.1, .84 if short else .95, tail, color, drift),
                             bank, 'none', f'{detail}. {use}', depth=dark, width=width))

for i, (name, tone, bank, detail) in enumerate(keys):
    for flavor, attack, release, color, drift, dark, width, use in profiles:
        onset = .003 + min(.093, attack * (.10 if tone == 'piano' else .17))
        color = max(.08, color - .23 if name.startswith('Felt') else color + (.08 if i == 7 else 0))
        sustain = .92 if bank != 'none' or tone == 'piano' else .27 if tone in ('bell','tine') else .95
        entries.append(entry(f'{name} {flavor}', tone, (onset, 2.7 + .13 * i, sustain, .16 + release * .31, color, drift),
                             bank, 'none', f'{detail}. {use}', depth=dark, width=width))

for i, (name, tone, texture, detail) in enumerate(synths):
    for flavor, attack, release, color, drift, dark, width, use in profiles:
        onset = min(.028, attack * .09) if tone in ('tine', 'bass') else min(.7, attack * .81)
        sustain = .14 if tone == 'tine' else .72 + .08 * width
        entries.append(entry(f'{name} {flavor}', tone, (.003 + onset, .42 + attack, sustain, .13 + release * .66, color, drift),
                             'none', texture, f'{detail}. {use}', depth=dark, width=width))

for name, tone, bank, texture, detail in textures:
    for flavor, attack, release, color, drift, dark, width, use in profiles:
        onset = .003 + attack * (.78 if tone in ('wind','texture') else .12)
        entries.append(entry(f'{name} {flavor}', tone, (onset, 2.6, .87, .23 + release * .78, color, drift),
                             bank, texture, f'{detail}. {use}', depth=dark, width=width))

assert len(entries) == 400
(project / 'Source' / 'FactoryExpansion.inc').write_text(
    '// Generated by scripts/generate-expansion.py. Keep legacy preset indices above this include.\n'
    + '\n'.join(entries) + '\n')

worship = list(worship_catalogue.single_presets(entry))
assert len(worship) == 250
(project / 'Source' / 'WorshipPresets.inc').write_text(
    '// Generated by scripts/generate-expansion.py. Keep legacy sound indices stable.\n'
    + '\n'.join(worship) + '\n')

original_text = (project / 'Source' / 'BMA.h').read_text()
rows = re.findall(r'^    \{ "([^"]+)", Tone::(\w+),.*?"([^"]+)"(?:,| )', original_text + '\n' + '\n'.join(entries + worship), re.M)
assert len(rows) == 750, len(rows)
assert len({name for name, _, _ in rows}) == 750

setups = list(worship_catalogue.performances([name for name, _, _ in rows]))
assert len(setups) == len({name for name, _, _, _ in setups}) == 125

def number(value):
    return f'{value:.3f}f'

def performance_entry(setup):
    name, description, mix, fx = setup
    slots = [f'{{ {patch}, {number(level)}, {number(pan)}, {low}, {high} }}'
             for patch, level, pan, low, high in mix]
    slots += ['{}'] * (4 - len(slots))
    return f'    {{ "{name}", "{description}", {{ {{ ' + ', '.join(slots) + ' } }, ' + ', '.join(map(number, fx)) + ' },'

(project / 'Source' / 'WorshipPerformances.inc').write_text(
    '// Generated by scripts/generate-expansion.py. This bank follows the 19 legacy performances.\n'
    + '\n'.join(map(performance_entry, setups)) + '\n')

families = {
    'piano':'Acoustic and electric grands', 'tine':'Electric pianos and FM keys', 'reed':'Reed electric pianos',
    'pad':'Worship and analog pads', 'strings':'Recorded strings and ensemble colors', 'synth':'Synths',
    'organ':'Organs', 'bass':'Bass', 'bell':'Bells and mallets', 'texture':'Cinematic textures',
    'wind':'Woodwinds', 'brass':'Brass', 'pluck':'Plucked instruments',
}
guide = ['# BMA Sound Guide', '',
         'BMA includes 750 factory sound presets and 144 performance presets. Search names, descriptions, or families in the instrument’s **Library**. '
         'The expanded banks combine recorded articulations and original synth designs with named performance profiles.',
         '',
         'For worship, start with **Velvet Prayer Pad Warm**, **Chapel Organ Pad Prayer**, or **Studio B Grand Warm**. '
         'For natural strings, try **Solo Violin Arco Direct**, **Solo Cello Arco Warm**, and **Violin Section Spiccato Bright**.',
         '']
for tone, title in families.items():
    guide.extend([f'## {title}', '', '| Preset | Sound |', '| --- | --- |'])
    guide.extend(f'| {name} | {detail} |' for name, family, detail in rows if family == tone)
    guide.append('')
guide.extend(['## Worship and producer performances', '', 'A performance loads a complete mix across the eight-layer mixer. '
              'The 125 new performances include worship stacks, splits, and layered producer bells.', '',
              '| Performance | Sounds and layout |', '| --- | --- |'])
guide.extend(f'| {name} | {detail} |' for name, detail, _, _ in setups)
guide.append('')
(project / 'SOUNDS.md').write_text('\n'.join(guide))
