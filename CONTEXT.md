# OBS Flash Card

The project presents text from prepared cards and speaks their spoken text
while the card is shown in OBS.

## Language

**Card**:
A single visible flash card with a text shown on the card and separate text
used for speech.

**Card Collection**:
A named set of cards. A collection is classified as common or topic-specific.

**Common Collection**:
A collection whose cards come from one common CSV file. Importing that CSV
replaces the collection.

**Topic Collection**:
A collection named from a topic CSV file. Topic collections are retained in a
collection registry and selected from a dropdown.

**Card Text**:
The text rendered visibly on a flash card.

**Spoken Text**:
The text spoken aloud when a card is played.

**Card Speech backlog**:
The audible playback of a Card's Spoken Text. Card Speech can be muted; while
muted, no Card starts speaking, whether played manually or through Autoplay.

**Selected Card**:
The Card currently chosen from a Card Collection. If its collection is rebuilt,
the same Card remains selected when possible; otherwise the nearest remaining
Card is selected. Its row highlight and the list's scroll position are retained.

**Collection Registry**:
The persisted registration of the Common CSV path and named topic collections
with their CSV file paths.

**Settings Profile**:
The appearance, speech, card-view, autoplay, and window-layout choices that
can be imported from or exported to a JSON file.

**Autoplay**:
Sequential playback of cards in a selected Topic Collection. It advances after
speech finishes and the configured gap expires.
