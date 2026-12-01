# OBS Flash Card

An OBS Studio plugin that turns pasted text into on-screen flash cards and speaks
the selected paragraph aloud.

## Features

- Import paragraphs or cards from CSV
- Previous/Next paragraph controls
- Edit flash-card text independently from the paragraph used for speech
- Optionally keep card text synchronized with the selected paragraph
- Import CSV flash cards with `Flash-Card-Text,Text` columns
- Click an imported card to display and speak its row text
- Open **Settings** for card size, colors, font, voice, and speech rate
- Adjustable card size, text size, text color, and background color
- Spoken paragraphs using macOS `say`, Linux `espeak-ng`/`espeak`, or Windows
  PowerShell speech synthesis
- Automatically creates and updates `Flash Card Text` and
  `Flash Card Background` sources in the current OBS scene

## Requirements

- OBS Studio 28 or newer
- OBS Studio source development headers and `libobs`
- CMake 3.16+
- Qt 6 (Qt 5 is detected as a fallback)

## Build

Build inside an OBS source/plugin SDK environment:

```sh
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -Dlibobs_DIR=/path/to/obs-studio/build \
  -DCMAKE_PREFIX_PATH=/path/to/Qt
cmake --build build --parallel
```

Install the resulting `obs-flash-card.so`, `.dll`, or `.plugin` in the OBS plugin
directory appropriate for your platform.

## macOS installation

Building against only the OBS.app bundle does not provide the complete
development SDK. Build with a local OBS Studio source checkout, then install the
module below the OBS user plugin directory:

```text
~/Library/Application Support/obs-studio/plugins/obs-flash-card.plugin
```

Open OBS and enable **View > Docks > Flash Card**.