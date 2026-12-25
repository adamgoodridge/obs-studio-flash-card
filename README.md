# OBS Flash Card

An OBS Studio plugin that turns pasted text into on-screen flash cards and speaks
the selected paragraph aloud.

## Features

- Separate **Common** and **Topics** collection tabs
- Import CSV cards with `Flash-Card-Text,Text` columns and an optional unique
  `Card-Id` column
- Persist the collection registry and restore the active collection/card
- Reload all topics and preserve cached cards if a CSV is missing
- Topic dropdown with add/remove controls
- Click or double-click a card to display it and optionally speak it with
  **Speak on Select**
- Topic-only autoplay with a configurable 0–5 second gap
- Open **Settings** for card size, hex/preset colours, font, voice, view,
  radius, autoplay gap, and Speak on Select
- Import/export validated, versioned settings JSON
- List or icon card views
- Single rounded image layer in OBS
- Spoken paragraphs using macOS `say`, Linux `espeak-ng`/`espeak`, or Windows
  PowerShell speech synthesis
- Automatically creates and updates `Flash Card Text` and
  `Flash Card Background` sources in the current OBS scene
- Stream Deck XL companion with bidirectional selection, paging, Speak on
  Select, and Play controls

## Requirements

- OBS Studio 28 or newer
- OBS Studio source development headers and `libobs`
- CMake 3.16+
- Qt 6 (Qt 5 is detected as a fallback)
- SIMDe (included with the OBS development dependencies or installed separately)

## Build

Build inside an OBS source/plugin SDK environment:

Replace the two paths below with locations on your machine:

```sh
OBS_SOURCE_DIR="/path/to/obs-studio"
OBS_QT_PREFIX="/path/to/matching-obs-qt6-sdk"

cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DOBS_SOURCE_DIR="$OBS_SOURCE_DIR" \
  -DCMAKE_PREFIX_PATH="$OBS_QT_PREFIX"
cmake --build build --parallel
```

On macOS, CMake also uses `/Applications/OBS.app` for `libobs` and
`obs-frontend-api`, and links against the Qt frameworks bundled by OBS so the
plugin uses the same Qt runtime as the host. Set
`-DOBS_APP_DIR=/path/to/OBS.app` when OBS is installed elsewhere. A prebuilt SDK
may be supplied with
`-DOBS_DEPS_DIR=/path/to/obs-deps` instead of `OBS_SOURCE_DIR`. The
installed OBS application contains libraries but not the development headers,
so it cannot be used as the sole `OBS_SOURCE_DIR`.

`OBS_QT_PREFIX` must be the Qt6 SDK matching the Qt version bundled with OBS,
normally obtained from the matching `obs-deps` release. A different Homebrew or
system Qt version is rejected at configure time because mixing Qt runtimes
prevents OBS from loading the plugin.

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

## Stream Deck XL companion

Build installable macOS and Windows `.streamDeckPlugin` artifacts from the
[stream-deck-companion](stream-deck-companion) directory:

```sh
npm ci
npm run release
```

See [the companion installation and compatibility guide](stream-deck-companion/README.md)
for the 32-key profile layout, supported one-OBS/one-Deck scope, and release
verification checklist.