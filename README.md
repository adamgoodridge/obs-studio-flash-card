# OBS Flash Card

An OBS Studio plugin that turns pasted text into on-screen flash cards and speaks
the selected paragraph aloud.

## Features

- Separate **Common** and **Topics** collection tabs
- Import CSV cards with `Flash-Card-Text,Text` columns
- Persist the collection registry and restore the active collection/card
- Reload all topics and preserve cached cards if a CSV is missing
- Topic dropdown with add/remove controls
- Click or double-click a card to display and speak it
- Topic-only autoplay with a configurable 0–5 second gap
- Open **Settings** for card size, hex/preset colours, font, voice, view, radius, and gap
- Import/export validated, versioned settings JSON
- List or icon card views
- Single rounded image layer in OBS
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