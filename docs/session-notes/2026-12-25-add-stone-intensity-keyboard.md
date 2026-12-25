# Add Stone: Intensity hidden by the keyboard (25 Dec 2026)

PJ's report (screenshot from the phone): while typing a root descriptor in Add Stone, the keyboard covered Intensity, and the sheet wouldn't scroll far enough to reach Strong or Weak.

## Cause

The Form in the sheet doesn't leave room for the keyboard when the descriptor field is focused, so the field is half hidden and Intensity, the last section, sits under the keyboard.

## Change (`DhammaDiary/Views/AddStone/AddStoneSheet.swift`)

- When the descriptor field is focused, the sheet scrolls Intensity into view after the keyboard has come up (350 ms, the same approach as the note field).
- The descriptor field's return key is now Done and closes the keyboard.
- Dragging the form down closes the keyboard (`scrollDismissesKeyboard(.interactively)`).
- Debug launch options for screenshots: `-debug.addStone black|white` opens the sheet on Today; `-debug.focusDescriptor YES` focuses the descriptor field.

Stone Detail's edit form has the same layout, so it got the same three changes (`DhammaDiary/Views/StoneDetail/StoneDetailView.swift`). It builds; not checked on screen.

## Verification

- 122 tests pass on the DD Screens simulator.
- Simulator, with the software keyboard on: before, the field was half under the keyboard and Intensity hidden; after, Strong and Weak show above the keyboard.
  - Before: [../session-artifacts/2026-12-25-add-stone-intensity-keyboard-before.png](../session-artifacts/2026-12-25-add-stone-intensity-keyboard-before.png)
  - After: [../session-artifacts/2026-12-25-add-stone-intensity-keyboard-after.png](../session-artifacts/2026-12-25-add-stone-intensity-keyboard-after.png)

## Not verified

- On PJ's phone (iOS keyboard with a predictive bar and two languages is taller than the simulator's).
- The drag-to-dismiss and Done key by hand: the simulator can't be dragged or typed in from the terminal.
- Saved descriptor chips (the phone had two; the simulator has none), which make the Root section taller.
