"""Factory registrations and live keyboard setups for the Worship Collection."""

# Registration, engine, recording bank, oscillator voicing, envelope and character.
# Envelope values are attack, decay, sustain, release, brightness and motion.
registrations = [
    ("Gospel Concert Grand", "piano", "none", "warm", (.004, 3.5, .94, .42, .71, .18), "Stereo Yamaha C5 with continuous velocity transitions and a clear gospel chord attack"),
    ("Sunday Studio Grand", "piano", "studioGrand", "warm", (.005, 3.7, .91, .43, .62, .14), "Close stereo Steinway B with a rounded midrange and a confident right-hand melody"),
    ("Midnight Concert Grand", "piano", "none", "warm", (.009, 4.1, .95, .63, .37, .13), "Soft Yamaha C5 with reduced hammer brightness and a longer release for quiet gospel"),
    ("Chapel Knight Upright", "piano", "knight", "warm", (.004, 3.3, .92, .37, .59, .13), "Recorded Knight upright with a woody attack and intimate player perspective"),
    ("Velvet Knight Upright", "piano", "knight", "warm", (.008, 3.8, .91, .52, .33, .10), "Warm recorded upright voiced for soft prayer and sparse chords"),
    ("Sunday Yamaha Upright", "piano", "yamahaUpright", "warm", (.005, 3.5, .95, .32, .67, .11), "Recorded Yamaha upright with a more immediate attack for rhythmic accompaniment"),
    ("Sunday Gospel EP", "tine", "none", "warm", (.004, 2.6, .24, .45, .55, .38), "Velocity-sensitive FM tines with gentle stereo tremolo and a rounded release"),
    ("Dyno Chapel EP", "tine", "none", "warm", (.003, 1.8, .16, .30, .82, .58), "Brighter electric tines that cut through a band when played hard"),
    ("Amber Reed EP", "reed", "wurli", "warm", (.005, 2.5, .27, .33, .55, .36), "Recorded Wurlitzer-style reeds with a vocal midrange and touch-sensitive bark"),
    ("Glass Bridge EP", "piano", "electricGrand", "warm", (.004, 2.7, .90, .32, .75, .41), "Recorded CP80 electric grand with a firm bridge attack and stereo movement"),
    ("Altar Silk Pad", "pad", "none", "satin", (.70, 3.8, .91, 3.15, .41, .36), "Rounded detuned waves with slow stereo phase movement and a soft center"),
    ("Candlelight Analog Pad", "pad", "none", "velvet", (1.29, 4.5, .90, 3.8, .35, .29), "Dark, gentle saw cushion under quiet piano voicings"),
    ("Mercy Vowel Pad", "pad", "none", "vowel", (.82, 4.0, .90, 3.10, .45, .37), "Synthesized choir vowels that slowly open as chords build"),
    ("Golden Hour Pad", "pad", "none", "ember", (.46, 3.2, .92, 2.8, .48, .41), "A textured analog body with a restrained octave glow on strong notes"),
    ("Open Heaven Pad", "pad", "none", "halo", (1.04, 4.6, .90, 4.25, .48, .55), "Slow octave shimmer with soft upper harmonics and a wide tail"),
    ("Blue Dawn Pad", "pad", "none", "air", (1.2, 4.0, .87, 3.6, .40, .41), "A light fundamental with an airy upper layer that leaves room for vocals"),
    ("Sunday Fifths Pad", "pad", "none", "fifth", (.50, 3.5, .88, 2.9, .39, .31), "A stable fifth above a soft sustained tone for sparse church arrangements"),
    ("Soft Organ Cloud Pad", "pad", "none", "organ", (.92, 4.2, .94, 3.7, .42, .34), "Smooth organ partials with the attack and release of a worship pad"),
    ("Bowed Silk Pad", "pad", "none", "bowed", (.74, 3.7, .92, 3.2, .38, .44), "Filtered saw layers suggest a bowed section without a sharp attack"),
    ("Prayer Glass Pad", "pad", "none", "glass", (.85, 3.6, .88, 3.8, .40, .57), "Low-level glass FM over a restrained stereo pad"),
    ("Night Service Pad", "pad", "none", "drift", (1.3, 5.2, .86, 4.5, .29, .62), "Slow side-to-side pitch movement and a dark center for held chords"),
    ("Floodlight Pulse Pad", "pad", "none", "pulse", (.43, 3.5, .89, 2.9, .48, .74), "A gently animated pulse tone with rounded dynamics for a full band"),
    ("Sunday Chamber Violins", "strings", "ensemble", "warm", (.11, 2.7, .92, 1.1, .61, .28), "Recorded string section with a defined entrance and a clear melodic register"),
    ("Prayer Solo Violin", "strings", "violinSolo", "warm", (.09, 2.8, .95, .83, .51, .33), "Recorded solo violin with original bowed vibrato and a warm, lyrical release"),
    ("Sanctuary Solo Cello", "strings", "celloSolo", "warm", (.06, 3.1, .94, 1.0, .46, .22), "Recorded solo cello with strong low-mid body for melodies and layered chords"),
    ("Chapel Tremolo Violins", "strings", "violinTrem", "warm", (.13, 2.6, .90, 1.22, .57, .41), "Recorded tremolo bows brought forward by a gentle attack and a longer fade"),
    ("Gospel Cello Section", "strings", "cello", "warm", (.16, 3.2, .95, 1.45, .54, .31), "Recorded section cellos with a broad, legato bed under gospel piano"),
    ("Pizzicato Chamber Violin", "strings", "violinPizz", "warm", (.004, 1.6, .44, .29, .69, .21), "Recorded plucked violin section for rhythmic keys and clean accents"),
    ("Chapel Pipe Flutes", "organ", "pipeQuiet", "warm", (.036, 3.0, .99, .53, .50, .20), "Recorded soft pipe organ registration with a gentle wind onset"),
    ("Sanctuary Full Pipes", "organ", "pipeFull", "warm", (.039, 3.0, .99, .57, .68, .20), "Recorded full church organ registration with clear upper ranks"),
    ("Evening Drawbars", "organ", "none", "warm", (.012, .42, .96, .24, .46, .51), "Dark synthetic drawbars with rotary-style stereo motion"),
    ("Amen Brass", "synth", "none", "warm", (.064, .75, .81, .38, .73, .37), "Touch-shaped synth brass for chord stabs and melodic accents"),
    ("Soft Chapel Bass", "bass", "none", "warm", (.012, .53, .83, .23, .36, .34), "Rounded fundamental with restrained harmonics for left-hand splits"),
    ("Prayer Choir Aah", "pad", "none", "vowel", (.34, 3.0, .93, 1.92, .61, .57), "Synthesized open vowel pad with gradual formant movement and stereo detuning"),
    ("Evening Choir Ooh", "texture", "none", "warm", (.58, 3.2, .93, 2.25, .38, .36), "Synthetic round-vowel choir, useful beneath a grand or behind a lead"),
    ("Bowed Room Texture", "texture", "none", "warm", (1.14, 4.0, .91, 3.48, .35, .79), "Granulated recorded violin with a soft pitch center and slowly evolving tails"),
    ("Chapel Glock", "bell", "glock", "warm", (.004, 2.4, .11, .71, .66, .22), "Recorded glockenspiel with soft, medium, and loud mallet strikes"),
    ("Silver Chime Keys", "bell", "none", "warm", (.005, 2.9, .14, 1.28, .54, .45), "Pitched FM chimes with a softer attack and lingering metallic partials"),
    ("Sunday Warm Vibes", "bell", "vibes", "warm", (.006, 2.8, .17, .78, .43, .42), "Recorded vibraphone with gentle tremolo and mellow overtones"),
    ("Chapel Breath Flute", "wind", "flute", "warm", (.052, 2.6, .93, .66, .56, .34), "Recorded flute with measured onset, natural breath and a soft vibrato"),
    ("Concert Tubular Chime", "bell", "tubularBright", "warm", (.003, 4.0, .13, 1.36, .68, .18), "Recorded orchestral tubular chimes with soft and strong attacks and a long tuned ring"),
    ("Deep Bronze Tubular Bell", "bell", "tubularDeep", "warm", (.004, 3.8, .14, 1.24, .52, .16), "A second recorded tubular set with a weightier body and two strike velocities"),
    ("Velvet Hand Chime", "bell", "handChime", "warm", (.003, 3.0, .13, .82, .56, .26), "Recorded pitched hand chimes with a clear center and the metal's natural fade"),
    ("Gilded Bell Tree", "bell", "bellTree", "warm", (.003, 2.4, .11, .65, .71, .31), "Individual recorded bell-tree strikes with a light transient and natural high partials"),
    ("Night Run Glass Bell", "bell", "none", "warm", (.003, 2.15, .12, .48, .53, .42), "Glassy FM hook with detuned upper partials and a dry tail for space in a drum mix"),
    ("Pocket Music Box", "bell", "none", "warm", (.002, 1.60, .08, .36, .69, .16), "Music-box style struck comb with a quick accent and a narrow, stable center"),
    ("808 Pocket Bell", "bell", "none", "warm", (.002, .69, .025, .24, .61, .32), "Short tuned bell pluck with a clear transient that leaves room for an 808 bass"),
    ("Late Night RnB Bell", "bell", "none", "warm", (.006, 2.60, .15, .95, .44, .54), "Dark, rounded bell keys with stereo sidebands and a mellow release for legato chords"),
    ("Gospel Tine Bell", "bell", "none", "warm", (.003, 2.50, .20, .64, .62, .39), "Bell-like electric tines that soften at low velocity and brighten on chord accents"),
    ("Cinema Impact Bell", "bell", "none", "warm", (.009, 4.05, .18, 1.62, .48, .44), "Weighty tuned impact with a deep fundamental and long inharmonic resonance"),
]

textures = {"Evening Choir Ooh": "choir", "Bowed Room Texture": "granular"}
bell_models = {
    "Night Run Glass Bell": "crystal",
    "Pocket Music Box": "clockwork",
    "808 Pocket Bell": "pocket",
    "Late Night RnB Bell": "velour",
    "Gospel Tine Bell": "tines",
    "Cinema Impact Bell": "impact",
}

# Flavor changes are relative to the source registration's voicing.
profiles = [
    ("Stage", 1.00, 1.00, .00, .00, .28, .60, "Balanced for live playing"),
    ("Soft", 1.37, 1.16, -.18, -.07, .60, .46, "Soften the attack and tone for quiet passages"),
    ("Wide", 1.10, 1.20, -.01, .16, .34, .94, "Broader stereo spread with more movement"),
    ("Bloom", 1.65, 1.53, -.08, .08, .47, .77, "Slower onset and longer fade for overlapping chords"),
    ("Clear", .74, .79, .16, -.03, .17, .56, "Faster attack and extra presence for a full band"),
]

def single_presets(entry):
    for name, tone, bank, voicing, envelope, detail in registrations:
        a, d, s, r, colour, motion = envelope
        for flavor, attack, release, brightness, drift, warmth, width, note in profiles:
            controls = (a * attack, d, s, r * release, max(.10, min(.96, colour + brightness)),
                        max(.05, min(.95, motion + drift)))
            yield entry(f"{name} {flavor}", tone, controls, bank, textures.get(name, "none"),
                        f"{detail}. {note}.", voicing, warmth, width, bell_models.get(name, "classic"))

# Each group selects a playable starting sound plus five individually named companions.
# The levels are chosen for the instruments' relative loudness and the role of each hand.
groups = [
    ("Gospel Piano", "Gospel Concert Grand", .70, .29, False, [
        ("+ Prayer Pad", "Altar Silk Pad Stage"), ("+ Organ Cloud", "Soft Organ Cloud Pad Soft"),
        ("+ Bowed Pad", "Bowed Silk Pad Wide"), ("+ Candlelight", "Candlelight Analog Pad Bloom"),
        ("+ Golden Pad", "Golden Hour Pad Clear")]),
    ("Gospel EP", "Sunday Gospel EP", .77, .31, False, [
        ("+ Warm Pad", "Golden Hour Pad Stage"), ("+ Prayer Organ", "Soft Organ Cloud Pad Bloom"),
        ("+ Blue Dawn", "Blue Dawn Pad Wide"), ("+ Chapel Vowel", "Mercy Vowel Pad Soft"),
        ("+ Night Pad", "Night Service Pad Stage")]),
    ("Grand", "Sunday Studio Grand", .70, .30, False, [
        ("+ Chamber Strings", "Sunday Chamber Violins Stage"), ("+ Legato Cello", "Gospel Cello Section Bloom"),
        ("+ Solo Violin", "Prayer Solo Violin Wide"), ("+ Tremolo Strings", "Chapel Tremolo Violins Soft"),
        ("+ Warm Cello", "Sanctuary Solo Cello Stage")]),
    ("Chorus Piano", "Gospel Concert Grand", .69, .27, False, [
        ("+ Surround Pad", "Open Heaven Pad Wide"), ("+ Glass Air", "Prayer Glass Pad Wide"),
        ("+ Vowel Spread", "Mercy Vowel Pad Wide"), ("+ Bowed Room", "Bowed Room Texture Wide"),
        ("+ Velvet Pulse", "Floodlight Pulse Pad Wide")]),
    ("Choir Left", "Sunday Studio Grand", .74, .48, True, [
        ("/ Sunday Grand", "Prayer Choir Aah Stage"), ("/ Airy Grand", "Mercy Vowel Pad Wide"),
        ("/ Evening Grand", "Evening Choir Ooh Soft"), ("/ Dark Grand", "Mercy Vowel Pad Soft"),
        ("/ Open Grand", "Prayer Choir Aah Clear")]),
    ("Midnight Grand", "Midnight Concert Grand", .71, .25, False, [
        ("+ Air", "Blue Dawn Pad Soft"), ("+ Silken Glass", "Prayer Glass Pad Bloom"),
        ("+ Ribbons", "Night Service Pad Wide"), ("+ Plucked Violin", "Pizzicato Chamber Violin Soft"),
        ("+ Velvet Choir", "Evening Choir Ooh Bloom")]),
    ("Upright Prayer", "Chapel Knight Upright", .72, .29, False, [
        ("+ Candlelight", "Candlelight Analog Pad Soft"), ("+ Silk", "Altar Silk Pad Bloom"),
        ("+ Fifths", "Sunday Fifths Pad Soft"), ("+ Organ", "Soft Organ Cloud Pad Soft"),
        ("+ Cello", "Sanctuary Solo Cello Soft")]),
    ("Sunday Upright", "Sunday Yamaha Upright", .70, .25, False, [
        ("+ Bowed Strings", "Sunday Chamber Violins Wide"), ("+ Silk", "Altar Silk Pad Stage"),
        ("+ Air", "Blue Dawn Pad Clear"), ("+ Vibes", "Sunday Warm Vibes Soft"),
        ("+ Breath", "Chapel Breath Flute Stage")]),
    ("Glass Bridge", "Glass Bridge EP", .71, .27, False, [
        ("+ Air Pad", "Blue Dawn Pad Stage"), ("+ Vibes", "Sunday Warm Vibes Wide"),
        ("+ Night Pad", "Night Service Pad Soft"), ("+ Fifths", "Sunday Fifths Pad Bloom"),
        ("+ Soft Brass", "Amen Brass Soft")]),
    ("Amber Reed", "Amber Reed EP", .75, .27, False, [
        ("+ Choir", "Evening Choir Ooh Stage"), ("+ Pipe Flutes", "Chapel Pipe Flutes Soft"),
        ("+ Bowed Air", "Bowed Silk Pad Soft"), ("+ Halo", "Open Heaven Pad Bloom"),
        ("+ Chapel Strings", "Sunday Chamber Violins Soft")]),
    ("Piano and Mallets", "Gospel Concert Grand", .70, .24, False, [
        ("with Silver Chimes", "Silver Chime Keys Soft"), ("with Chapel Glock", "Chapel Glock Stage"),
        ("with Warm Vibes", "Sunday Warm Vibes Stage"), ("with Bell Halo", "Silver Chime Keys Bloom"),
        ("with Wide Glock", "Chapel Glock Wide")]),
    ("Pipe Chapel", "Chapel Pipe Flutes", .65, .25, False, [
        ("+ Cello", "Sanctuary Solo Cello Wide"), ("+ Gentle Choir", "Evening Choir Ooh Soft"),
        ("+ Low Pad", "Candlelight Analog Pad Stage"), ("+ Open Fifth", "Sunday Fifths Pad Stage"),
        ("+ Flute Air", "Chapel Breath Flute Soft")]),
    ("Full Sanctuary", "Sanctuary Full Pipes", .64, .25, False, [
        ("+ Violins", "Chapel Tremolo Violins Stage"), ("+ Singing Choir", "Prayer Choir Aah Wide"),
        ("+ Cello Section", "Gospel Cello Section Soft"), ("+ Halo", "Open Heaven Pad Stage"),
        ("+ Brass", "Amen Brass Clear")]),
    ("Wide Worship Pad", "Altar Silk Pad", .66, .25, False, [
        ("and Velvet", "Candlelight Analog Pad Wide"), ("and Choir", "Prayer Choir Aah Bloom"),
        ("and Vibes", "Sunday Warm Vibes Soft"), ("and Glass", "Prayer Glass Pad Soft"),
        ("and Strings", "Sunday Chamber Violins Bloom")]),
    ("Violin Lead", "Prayer Solo Violin", .69, .25, False, [
        ("+ Warm Analog", "Candlelight Analog Pad Stage"), ("+ Choir", "Evening Choir Ooh Wide"),
        ("+ Blue Air", "Blue Dawn Pad Bloom"), ("+ Felt Upright", "Velvet Knight Upright Soft"),
        ("+ Soft Pipes", "Chapel Pipe Flutes Stage")]),
    ("Cello Lead", "Sanctuary Solo Cello", .71, .29, False, [
        ("+ Quiet Air", "Blue Dawn Pad Soft"), ("+ Candlelight", "Candlelight Analog Pad Bloom"),
        ("+ Vowel Pad", "Mercy Vowel Pad Bloom"), ("+ Soft Upright", "Velvet Knight Upright Bloom"),
        ("+ Organ Cloud", "Soft Organ Cloud Pad Wide")]),
    ("Left-Hand Bass", "Sunday Gospel EP", .74, .43, True, [
        ("/ Sunday EP", "Soft Chapel Bass Stage"), ("/ Dyno EP", "Soft Chapel Bass Clear"),
        ("/ Warm EP", "Soft Chapel Bass Soft"), ("/ Stereo EP", "Soft Chapel Bass Wide"),
        ("/ Slow Keys", "Soft Chapel Bass Bloom")]),
    ("Cello Left", "Midnight Concert Grand", .71, .51, True, [
        ("/ Felt Grand", "Sanctuary Solo Cello Soft"), ("/ Studio Grand", "Gospel Cello Section Stage"),
        ("/ Wide Grand", "Sanctuary Solo Cello Wide"), ("/ Sunday Grand", "Gospel Cello Section Clear"),
        ("/ Prayer Grand", "Gospel Cello Section Bloom")]),
    ("Dyno Worship EP", "Dyno Chapel EP", .74, .26, False, [
        ("+ Split Strings", "Sunday Chamber Violins Clear"), ("+ Gold Pad", "Golden Hour Pad Bloom"),
        ("+ Chorus Air", "Blue Dawn Pad Wide"), ("+ Chimes", "Silver Chime Keys Clear"),
        ("+ Prayer Halo", "Open Heaven Pad Soft")]),
    ("Gospel Drawbars", "Evening Drawbars", .74, .25, False, [
        ("+ Brass Punch", "Amen Brass Stage"), ("+ Silk Pad", "Altar Silk Pad Clear"),
        ("+ Staccato Strings", "Pizzicato Chamber Violin Stage"), ("+ Wide Pipes", "Sanctuary Full Pipes Wide"),
        ("+ Amber Keys", "Amber Reed EP Clear")]),
    ("Producer Glass Bell", "Night Run Glass Bell", .72, .24, False, [
        ("+ Distant Pad", "Night Service Pad Soft"), ("+ Velvet Chime", "Velvet Hand Chime Soft"),
        ("+ Wider Hook", "Gilded Bell Tree Wide"), ("+ Air Halo", "Blue Dawn Pad Wide"),
        ("+ Pocket Strike", "808 Pocket Bell Stage")]),
    ("808 Bell Keys", "808 Pocket Bell", .71, .21, False, [
        ("+ Music Box", "Pocket Music Box Stage"), ("+ Dark Glass", "Night Run Glass Bell Soft"),
        ("+ Short Tines", "Gospel Tine Bell Clear"), ("+ Bronze Accent", "Deep Bronze Tubular Bell Clear"),
        ("+ Silver Attack", "Gilded Bell Tree Clear")]),
    ("RnB Bell Keys", "Late Night RnB Bell", .72, .26, False, [
        ("+ Velvet EP", "Sunday Gospel EP Soft"), ("+ Candlelight", "Candlelight Analog Pad Soft"),
        ("+ Hand Chime", "Velvet Hand Chime Wide"), ("+ Velvet Upright", "Velvet Knight Upright Soft"),
        ("+ Air Voices", "Evening Choir Ooh Soft")]),
    ("Gospel Bell Keys", "Gospel Tine Bell", .69, .24, False, [
        ("+ Prayer Pad", "Altar Silk Pad Stage"), ("+ Gospel Grand", "Gospel Concert Grand Soft"),
        ("+ Full Pipes", "Sanctuary Full Pipes Soft"), ("+ Bowed Silk", "Bowed Silk Pad Bloom"),
        ("+ Bright Chime", "Concert Tubular Chime Clear")]),
    ("Cinematic Bells", "Cinema Impact Bell", .68, .29, False, [
        ("+ Bronze Tube", "Deep Bronze Tubular Bell Stage"), ("+ Concert Chimes", "Concert Tubular Chime Soft"),
        ("+ Tremolo Strings", "Chapel Tremolo Violins Wide"), ("+ Halo Swell", "Open Heaven Pad Bloom"),
        ("+ Bell Tree", "Gilded Bell Tree Stage")]),
]

def performances(names):
    flavors = ("Stage", "Soft", "Wide", "Bloom", "Clear")
    patch_ids = {name: index for index, name in enumerate(names)}
    for group, foundation, level, support, keyboard_split, companions in groups:
        for index, (suffix, companion) in enumerate(companions):
            name = f"{group} {suffix}"
            primary = f"{foundation} {flavors[index]}"
            if group == "Choir Left":
                primary = ("Sunday Studio Grand Stage", "Gospel Concert Grand Soft", "Midnight Concert Grand Soft",
                           "Midnight Concert Grand Bloom", "Gospel Concert Grand Clear")[index]
            elif group == "Cello Left":
                primary = ("Midnight Concert Grand Soft", "Sunday Studio Grand Stage", "Sunday Studio Grand Wide",
                           "Gospel Concert Grand Clear", "Midnight Concert Grand Bloom")[index]
            split = keyboard_split or name.endswith("Split Strings")
            low_primary, high_support = (60, 59) if split else (0, 127)
            placement = "Left-hand split below C4" if split else "Full-keyboard layer"
            pan = (.04, -.04, .20, .09, .01)[index]
            mix = [(patch_ids[primary], level, 0, low_primary, 127),
                   (patch_ids[companion], support, -pan if split else pan, 0, high_support)]
            if not split and index in (2, 3):
                air = "Blue Dawn Pad Soft" if companion != "Blue Dawn Pad Soft" else "Candlelight Analog Pad Soft"
                mix.append((patch_ids[air], .11, -.16, 55, 127))
            space = (.26, .33, .40, .44, .20)[index]
            chorus = (.06, .12, .29, .16, .08)[index]
            if group == "Chorus Piano":
                chorus = min(.40, chorus + .14)
            description = f"{primary} with {companion}. {placement}."
            if len(mix) == 3:
                description += f" A quiet {air} layer enters at G3."
            fx = (space, .62 + .055 * index, chorus, (.02, .04, .06, .10, .02)[index], (.19, .31, .19, .23, .12)[index])
            yield name, description, mix, fx
