# Drafted questions for every picked passage, marked as not vetted (30 Nov 2026)

PJ asked for questions for the rest of the selections, and for the review page to make clear which questions haven't been vetted.

## Questions

- Claude drafted the 78 empty questions on passages that have ranges (69 In the set, 9 Maybe), in the style of the shipped ones: about today, plain, usually two questions, British spelling. Sibling passages from the same sutta were read first so the questions don't repeat each other.
- Every question on a passage not yet in the app is now flagged `questionDraft: true` in `selections.json`: the 78 new ones plus the 72 drafted on 24 and 27 Nov. Git history shows PJ hadn't edited any of those 72. The 13 shipped questions are unflagged.

## Review page

- A **Draft questions** filter, a "draft Q" badge in the list, a count in the header and on the Sequence tab, and a "draft" tag on Sequence rows.
- In the panel: a note above the question, a **Mark as vetted** button (and **Mark as draft** to undo), and a dashed rule plus "Draft question · not vetted" in the phone preview.
- Editing a question doesn't vet it; the button does. A question PJ writes into an empty field isn't a draft.
- `export_source.py` doesn't copy the flag, so it never reaches the app.
- `server.py`: `selections.json` now has a `rev`. A save from a page holding an older `rev` is refused with "selections.json changed outside this page. Reload…". This stops an open tab from overwriting changes made by a script, as these drafts were.

![Draft question in the panel](../session-artifacts/2026-11-30-draft-questions-01.png)
![Sequence with draft tags](../session-artifacts/2026-11-30-draft-questions-02.png)

## Verification

- Headless Chrome: header count (150), panel note, Mark as vetted then Mark as draft (both saved), Draft questions filter (150 rows), Sequence count (141 In the set). No script errors. A stale save was refused with 409.
- `export_source.py --check`: no question errors. It reports 5 other issues, all PJ's selections, left for PJ: AN 10.76 · 2 highlight 112 characters; MN 10 · 5 and SN 22.95 · 4 have no highlight; SN 22.101 widget excerpt 461 characters; `an8.54-dighajanu` used twice. It also notes `sn46.51-nourishing` is in the app but no longer in the set.
- Not done: no export, app build or simulator run; the app is unchanged.
