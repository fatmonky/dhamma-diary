# The highlight, marked in the passage

PJ (29 Nov 2026): the highlight of each sutta excerpt isn't very visible in the app. It wasn't marked at all: `Passage.highlight` was used only by the widgets (spec 8.9), and the app showed the passage as one plain italic block. PJ chose "brighter + brown rule" from four options (brighter only, brown highlighter tint, pull quote above) and asked for it bold too.

## Change (spec 8.10)

- `PassageView` (`DhammaDiary/Views/Diary/TonightView.swift`), used by Tonight, Entries and Passages:
  - the rest of the passage is `Color.primary.opacity(0.72)`;
  - the highlight's words, found in the first segment that contains them, are full white and bold (`AttributedString` range);
  - a 3pt robe-brown capsule sits 11pt into the left margin beside that segment.
- In the 86 passages, 12 highlights are a whole segment, 74 are part of one, none are missing, and 7 appear in more than one segment (the first is marked).

## Verification

- Tests pass; simulator checked on Tonight and on an open passage in Passages:
  - ![Tonight](../session-artifacts/2026-11-29-passage-highlight-01.png)
  - ![Passages](../session-artifacts/2026-11-29-passage-highlight-02.png)
- Not checked: on the phone; a passage whose highlight segment is the first or last in a block next to "…"; larger Dynamic Type sizes (the bar should grow with the segment).
