from copy import copy
from pathlib import Path
from argparse import ArgumentParser
from zipfile import ZIP_DEFLATED, ZipFile

parser = ArgumentParser(description='Package the native BMA builds for download.')
parser.add_argument('input', type=Path, help='Directory with both build ZIPs')
parser.add_argument('output', type=Path, help='Directory for the installation ZIPs')
options = parser.parse_args()
originals, release = options.input, options.output
release.mkdir(parents=True, exist_ok=True)
common = {'README.md', 'SOUNDS.md', 'BarlowCondensed-OFL.txt', 'Salamander-LICENSE.txt', 'Greg-Sullivan-LICENSE.txt', 'VSCO-CE-LICENSE.txt'}
start_here = {
    'Windows-x64': """BMA for Windows x64

Extract the entire ZIP before opening or copying any files.

To play without a DAW:
Open Standalone, then double-click BMA.exe. Choose your audio output
and enable your MIDI keyboard from Audio / MIDI. Open SOUNDS.md
for the factory sound guide.

To install the VST3 in your DAW:
Copy the entire VST3/BMA.vst3 folder to:
    C:\\Program Files\\Common Files\\VST3
Allow the copy if Windows requests administrator permission. Rescan
plugins in your DAW and add BMA to a software instrument track.
""",
    'macOS-universal': """BMA for Mac (Apple Silicon and Intel)

Extract the entire ZIP before opening or copying any files.

To play without a DAW:
Move Standalone/BMA.app to Applications and open BMA. Choose your
audio output and enable your MIDI keyboard from Audio / MIDI. Open SOUNDS.md
for the factory sound guide.

To install the VST3 in your DAW:
Copy VST3/BMA.vst3 to ~/Library/Audio/Plug-Ins/VST3.

To install the Audio Unit for Logic Pro:
Copy AU/BMA.component to ~/Library/Audio/Plug-Ins/Components.

In Finder, choose Go > Go to Folder to open these paths. Create the
VST3 or Components folder if needed, then restart or rescan your DAW.

This build is unnotarized. If macOS blocks the standalone app at
first launch, review the prompt in System Settings > Privacy &
Security. Use Open Anyway if you trust this release.
""",
}

for platform, instructions in start_here.items():
    name = f'BMA-{platform}'
    emitted = set()
    with ZipFile(originals / f'{name}.zip') as source, ZipFile(release / f'{name}.zip', 'w', compression=ZIP_DEFLATED, compresslevel=5) as zip_out:
        zip_out.writestr(f'{name}/START HERE.txt', instructions)
        for entry in source.infolist():
            if entry.filename not in common and not (
                entry.filename.startswith(('Standalone/', 'VST3/BMA.vst3/', 'AU/')) or entry.filename == 'VST3/'
            ):
                continue
            updated = copy(entry)
            updated.filename = f'{name}/{entry.filename}'
            zip_out.writestr(updated, source.read(entry), compress_type=ZIP_DEFLATED, compresslevel=5)
            emitted.add(entry.filename)
    with ZipFile(originals / f'{name}.zip') as source, ZipFile(release / f'{name}.zip') as packed:
        assert set(packed.namelist()) == {f'{name}/{item}' for item in emitted} | {f'{name}/START HERE.txt'}
        assert all(packed.getinfo(f'{name}/{item}').CRC == source.getinfo(item).CRC for item in emitted)
        assert all(packed.getinfo(f'{name}/{item}').external_attr == source.getinfo(item).external_attr for item in emitted)
