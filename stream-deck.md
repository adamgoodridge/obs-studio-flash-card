# Stream Deck Integration

## User Story

As a user, I want a Stream Deck XL to mirror and control the active OBS Flash
Card collection without losing selection or presentation state when a card list
changes.

## Scope

The first version is a companion plugin shipped from this repository for
macOS and Windows. It supports one Stream Deck XL (32 keys) and one active OBS
Studio instance.

The Deck mirrors the collection active in the OBS Flash Card dock. It cannot
select a collection independently. Selecting a Card from either surface updates
the other immediately.

Smaller Deck layouts are unsupported, display an unsupported-layout state, and
do not send card actions.

## Key Layout

Keys are numbered from left to right and top to bottom:

| Keys | Action |
| --- | --- |
| 1 | Back to the parent Stream Deck profile |
| 2-28 | Card keys, up to 27 per page |
| 29 | Previous Page |
| 30 | Next Page |
| 31 | Toggle Speak on Select |
| 32 | Play the Selected Card or stop speech |

Card keys show truncated Card Text. The Selected Card uses a green background
while speaking and yellow otherwise; other Cards use a neutral background.
Unused keys are blank and disabled. No custom key images are required in the
first version.

Previous Page and Next Page are disabled at their respective boundaries. Paging
does not change the Selected Card. Selection changes made outside the Deck
automatically move the page to keep the Selected Card visible.

## Selection and Card Data

Each collection remembers its own Selected Card. On reload:

1. Use the optional `Card-Id` when present.
2. For legacy rows without an ID, match Card Text and Spoken Text, then use the
   previous position to break duplicate ties.
3. If the Card no longer exists, select the nearest remaining Card.

`Card-Id` is an optional CSV header. Existing `Flash-Card-Text,Text` files
remain supported. IDs may be blank, but duplicate nonblank IDs reject the whole
reload and preserve the prior collection and selection.

A readable header-only CSV is a valid empty collection. It has no Selected Card;
card, page, and Play keys are disabled, while Speak on Select remains available.
Unreadable or malformed input preserves the previously loaded collection.

## Presentation and Rebuilds

Presentation State means the OBS source's global size, position, font, and
appearance. It is retained across list rebuilds and is not stored per Card.

Rebuilds apply to imports, individual reloads, reload-all operations, topic
changes, and external edits. A successful rebuild commits the new list, restored
selection, current Card Text, and Deck highlight together. A failed rebuild
preserves the previous list and state.

## Speech

Speak on Select is global, exposed in OBS settings, persisted in settings, and
included in versioned Settings Profile import/export. The OBS setting and Deck
toggle mirror one another.

When Speak on Select is disabled, selecting a Card updates selection and
highlights only. When enabled, selecting a Card stops current speech and starts
the Card's Spoken Text from the beginning.

Play starts the Selected Card's Spoken Text without changing selection. It is
disabled if no Card is selected or the Spoken Text is empty. While speech is
active, the key shows Stop, which stops speech and autoplay without changing
selection.

## Connection and Failure Behavior

OBS Flash Card owns state and validates commands. The Stream Deck companion
connects through a loopback-only, versioned interface and receives a full state
snapshot.

If OBS is unavailable, the Deck shows an offline state and ignores Card actions.
Reconnect performs a full resynchronization. If OBS and the companion have
incompatible protocol versions, the Deck shows a version-mismatch state and
does not send commands.

### Protocol v2

OBS listens on TCP port `32123` at `127.0.0.1` and accepts one companion
connection. Messages are newline-delimited compact JSON. Every message contains
an integer `protocolVersion`.

Connecting immediately yields a complete `snapshot` containing the active
collection, all Card identities and text, Selected Card index, current page,
page count, `cardsPerPage`, and `speakOnSelect`. Reconnecting always yields a
new complete snapshot. `speechActive` reports whether Card Speech is currently
playing so the selected Deck key can change from green during playback to yellow
after playback stops.

Supported commands in protocol v2 are:

- `select-card` with a nonnegative integer `cardIndex`
- `set-page` with a nonnegative integer `page`
- `set-speak-on-select` with a boolean `enabled`
- `play-selected` with no additional fields
- `stop-speech` with no additional fields

OBS rejects malformed JSON, unknown fields, out-of-range values, and incompatible
versions without changing controller state. Successful commands receive a
`command-accepted` message followed by a complete snapshot.

## Acceptance Criteria

- [ ] A Stream Deck XL displays the active OBS Flash Card collection in the
  defined 32-key layout.
- [ ] OBS and Deck selection stay synchronized in both directions.
- [ ] The Deck pages through more than 27 Cards without changing selection.
- [ ] Speak on Select persists, synchronizes, and controls selection-time speech.
- [ ] Play speaks the current Selected Card; Stop ends speech and autoplay
  without changing selection.
- [ ] Collection switching restores each collection's own selected identity.
- [ ] Reloads preserve presentation geometry and restore selection by Card ID,
  legacy identity, or nearest-row fallback.
- [ ] Card Text refreshes to current data after a successful rebuild.
- [ ] Failed reloads preserve the prior collection and visual state.
- [ ] Duplicate nonblank Card IDs reject the reload.
- [ ] Empty collections and missing Spoken Text expose the specified disabled
  states.
- [ ] Offline, reconnect, unsupported-layout, and version-mismatch states do not
  send invalid actions.
- [ ] macOS and Windows companion packages are available from this repository.
