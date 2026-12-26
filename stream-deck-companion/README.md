# OBS Flash Card Stream Deck XL Companion

The companion mirrors one OBS Flash Card dock on one Stream Deck XL. It requires
OBS Flash Card and Stream Deck 7.1 or newer on macOS 13+ or Windows 10+.

## Support scope

- One local OBS Studio instance.
- One Stream Deck XL with a 4 x 8, 32-key layout.
- One preconfigured profile containing the **OBS Flash Card Mirror** action on
  all 32 keys.
- Loopback-only control on `127.0.0.1:32123`.

Smaller and larger Stream Deck layouts are intentionally unsupported. The
companion displays an unsupported-layout state and does not send Card actions.

## Install

1. Start OBS Studio with the matching OBS Flash Card plugin installed.
2. Download the `.streamDeckPlugin` file for macOS or Windows.
3. Double-click the file to install it in the Stream Deck application.
4. Place the mirror action in all 32 XL keys using the documented order:
   Back, 27 Card keys, Previous, Next, Speak on Select, and Play/Stop.

The OBS and companion protocol versions must match. A version mismatch is shown
on the Deck and no commands are sent. Reconnecting to OBS always requests a full
state snapshot.

Key titles automatically scale and wrap to fit. Long Card Text is truncated.

## Build and package

Requirements: Node.js 24 or newer.

The companion source is TypeScript. Tests use Node's built-in TypeScript
stripping to run directly against the source; Rollup builds the plugin bundle.
Its `shared/key-builder` package provides the generic key-grid construction
used here and by the sibling Stream Deck Word Prediction project.

VS Code formats TypeScript, JavaScript, and JSON on save with the recommended
Prettier extension. The repository configuration uses tabs for source code and
two spaces for JSON; generated plugin bundles are excluded.
The plugin bundle and its source map are generated and not tracked by Git;
run `npm run build` after installing dependencies to create them.

```sh
npm ci
npm run release
```

For development, run `npm run watch`. It enables Stream Deck developer mode,
replaces any installed copy of the plugin with a link to this local plugin
directory, then rebuilds and restarts it after each successful build. Developer
mode remains enabled after the watcher stops; disable it with `npx --yes @elgato/cli dev
--disable` when no longer needed.

Release verification runs type checking, interaction tests, compatibility
checks, plugin validation, and produces:

```text
dist/obs-flash-card-0.1.0.0-macos.streamDeckPlugin
dist/obs-flash-card-0.1.0.0-windows.streamDeckPlugin
```

The package contents are platform-neutral; platform-labeled files are provided
for release clarity and both retain the same validated manifest and protocol.

## Release verification

Run the automated release command, then verify this checklist with one OBS
Studio instance and one physical Stream Deck XL:

1. Start with OBS unavailable: the Deck shows offline and Card, page, and Play
   keys do not send actions.
2. Start OBS: reconnect renders a full snapshot and the selected Card page.
3. Select Cards from the Deck and OBS; both selection highlights agree and
   OBS-side selection changes page the Deck into view.
4. Disable and enable Speak on Select, confirming selection speech follows the
   setting and the setting persists.
5. Use Previous/Next without changing the Selected Card, then press Play and
   confirm speech starts without changing selection or page. While speech is
   active, press Stop and confirm speech and autoplay stop.
6. Verify an empty collection leaves Card/page/Play disabled while Speak on
   Select remains available.
7. Connect a non-XL layout: it shows the unsupported-layout state and sends no
   Card actions.
8. Reload valid and malformed CSV files: valid reloads restore selection;
   malformed reloads preserve the prior Cards, selection, and OBS presentation.
9. Disconnect and reconnect OBS, and verify a fresh complete snapshot.
10. For protocol mismatch testing, temporarily use an incompatible companion:
    it shows version mismatch and sends no commands.
