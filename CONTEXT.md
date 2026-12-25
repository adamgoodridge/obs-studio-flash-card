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

**Card ID**:
An optional stable identifier supplied with a Card in a CSV. When present, it
preserves a Card's identity when its Card Text or Spoken Text changes. Nonblank
Card IDs are unique within a Card Collection.

**Spoken Text**:
The text spoken aloud when a card is played.

**Card Speech backlog**:
The audible playback of a Card's Spoken Text. Card Speech can be muted; while
muted, no Card starts speaking, whether played manually or through Autoplay.

**Selected Card**:
The Card currently chosen from a Card Collection. Card ID is preferred when it
is available; legacy Cards match by Card Text and Spoken Text, using the
previous position to break duplicate ties. If that Card is removed, the nearest
remaining Card is selected.

**Presentation State**:
The OBS source's global size, position, font, and appearance. Presentation State
belongs to the card display and is retained when a Card Collection is rebuilt;
it is not stored separately for each Card.

**Selection Highlight**:
The Stream Deck indication that a Card key represents the Selected Card. It is
controller state and is restored independently from Presentation State after a
Card Collection is rebuilt.

**Controller Collection**:
The Card Collection currently active in the OBS dock. A Stream Deck mirrors this
collection and cannot independently select a different collection.

**Controller Page**:
A 27-Card window into the Controller Collection shown on the Stream Deck. The
page automatically moves to keep the Selected Card visible when selection
changes outside the Deck.

**Collection Selection**:
The last valid Selected Card remembered for a Card Collection. Returning to a
collection restores its own selection rather than reusing another collection's
row index.

**Speak on Select**:
A persistent controller setting that determines whether selecting a Card starts
its Spoken Text. When disabled, selection changes the highlight and Presentation
State without starting speech. A Card played from the controller stops current
speech and starts its Spoken Text from the beginning.

**Collection Registry**:
The persisted registration of the Common CSV path and named topic collections
with their CSV file paths.

**Settings Profile**:
The appearance, speech, card-view, autoplay, and window-layout choices that
can be imported from or exported to a JSON file.

**Autoplay**:
Sequential playback of cards in a selected Topic Collection. It advances after
speech finishes and the configured gap expires.
