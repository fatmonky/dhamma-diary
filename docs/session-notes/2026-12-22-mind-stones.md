# Check-ins log a stone, and show as stones (spec 9.12)

22 Dec 2026. From PJ's three marked-up screenshots from build 14.

## Changes
1. **A slide on Today logs a stone too** ("right now, a noisy mind doesn't register a black stone"). On release, above the midline logs a black stone and below it a white stone, at the check-in's time. Exactly in between (50) logs none. The stone has no note, roots or intensity. The line reads "Noted at 20:53: fairly noisy, with a black stone. Undo", and Undo removes both. `TodayView.recordMind`, `MindDaySummary.stoneType(for:)`.
2. **Mini stones in place of the brown line.** Each check-in is a small stone where it was logged, shaded white (still) to black (noisy), with a faint grey rim so black shows on the dark background. `MindStoneMark` in `MindReviewSection.swift`, used by `MindSparklineChart` (Today, Review's calendar day, This week: 11pt, 7pt when compact) and `MindDayChart` (Review's Mind today, Daily Review: 12pt). The line is gone in all of them.
3. **The note stays in view while typing.** Add Stone and stone detail's editor scroll the form as the note changes and when it gains focus, so the last line sits above the keyboard (`ScrollViewReader`, `scrollTo(…, anchor: .bottom)`).

## Decisions taken without asking
- The midline (50) decides the colour, the same dashed line as in the chart. An "in between" of 55 logs a black stone.
- Check-ins from the widget and Siri don't log a stone: they already have their own stone buttons and phrases, so it would log twice.
- The stone detail editor got the same scrolling fix, since that's where a note gets added to a check-in's stone.

## Checks
- 122 tests pass (4 new in `MindStoneTests`).
- Simulator ("DD Screens", iOS 26.2), with three sample check-ins (82, 18, 47):
  - Today's chart: [01](../session-artifacts/2026-12-22-mind-stones-01-today-chart.png)
  - Review's Mind today: [02](../session-artifacts/2026-12-22-mind-stones-02-review.png)

## Not checked
- A real slide logging its stone, the "with a black stone" line and Undo: the simulator can't be pressed and dragged from here. Logic is the tested `stoneType(for:)` plus a few lines in `recordMind`.
- The note scrolling with the keyboard: needs typing on the phone.

## 23 Dec: the stone shows the shade while sliding
PJ, from a screenshot of a slide on the phone: "as the stone slides up, it should progressively look blacker until it becomes totally black; as it slides down to still, it should look more white."
- `TodayView.shadedStone` layers the black stone over the white one, with the black one's opacity following the noise (`1 - MindDaySummary.stoneWhite`): mid grey at in between, black at noisy, white at still. It eases in over 0.2s as the slide starts, and returns to the displayed stone on release.
- Shading by noise level, not starting from the displayed stone, so the stone you slide is the shade its mini stone will be in the chart, and the midline where it becomes a black stone sits at mid grey.
- Near noisy: [slide 85](../session-artifacts/2026-12-23-mind-stones-slide-85.png); near still: [slide 20](../session-artifacts/2026-12-23-mind-stones-slide-20.png) (frozen with `-debug.mindSlide`).
- Installed on PJ's iPhone from Xcode.

## 23 Dec: screen recording
- [2026-12-23-mind-stones-slide-demo.mp4](../session-artifacts/2026-12-23-mind-stones-slide-demo.mp4): a slide up to noisy (the stone darkens, "very noisy, with a black stone", black count 0 → 1), then down to still (white, "very still, with a white stone", white count 0 → 1).
- The simulator can't be dragged from here, so the slides are played by a DEBUG-only launch option, `-debug.mindSlideDemo YES` (`TodayView.playSlideDemo`). It drives the same state a finger does and lets go through `endPress(record: true)`. Recorded with `xcrun simctl io … recordVideo` on a fresh install.
