# A gentle reminder to reflect (spec 11)

4 Dec 2026, branch `diary-reminder`. Trello: "Dhamma Diary: a gentle reminder after a few days without reflecting".

## What it does
- If a few days pass without a diary entry, one local notification arrives at **8pm**: title "Tonight's passage", subtitle the passage reference and title, body that evening's one-line highlight. No counts of missed days, no streaks.
- Tapping it opens **Diary › Tonight**, also on a cold launch.
- **Off until turned on**, in Review's "Mind today" card under the check-in reminders. After **3 days** by default, adjustable 2–7 from a menu. Not offered in onboarding.
- **Once only:** after it fires, nothing more until the next entry.

## Decisions taken from the card's proposed defaults
- Only a saved diary entry counts as reflecting (not stones or check-ins).
- 8pm, once, off by default, 3 days (2–7).
- **One change:** the count starts at the later of the latest entry's reflection day and the day the reminder was turned on. The card proposed counting from the first day the app was opened; that would mean someone turning it on after a long gap is never reminded (the time has already passed), so the day it was turned on is used instead. It covers new users too.

## How it works
- `DhammaDiary/Utilities/DiaryReminder.swift`:
  - `DiaryReminderSchedule.fireDate` (pure, tested): 20:00 on the reflection day N days after the later of the last entry and the turn-on day, or nil if that has passed.
  - `DiaryReminder`: one pending notification (`diaryreminder.next`), replaced on every refresh. Reuses the check-ins' permission request and `Status`.
- Refreshed when an entry is saved on Tonight, when an entry is deleted (blanked) in entry detail, when the app becomes active, and when the setting changes.
- `AppDelegate` routes its tap through `MindCheckRouter.tonightRequested` to `ContentView`, which opens Diary › Tonight.
- `JournalStore.latestEntryDay(in:)` fetches only the newest entry.
- Review copy: the check-in line now reads "Check-in reminders are off." / "Check-ins: 3 a day ⌄ 9am–9pm", so the two lines read apart.
- Spec section 11 added; section 1, `AGENTS.md` (the second notification exception) and the privacy policy's Reminders section updated.

## Checks
- 118 tests pass (9 new in `DiaryReminderTests`: N days at 8pm, adjustable and clamped, after-midnight entries count for the day before, turning on later restarts the count, new users, fires once, a new entry moves it on, latest entry lookup).
- Simulator ("DD Screens", iOS 26.2), with launch arguments since the simulator can't be tapped from here:
  - Off: [01](../session-artifacts/2026-12-04-diary-reminder-01-off.png)
  - On, "after 3 days ⌄ at 8pm": [02](../session-artifacts/2026-12-04-diary-reminder-02-on.png)
  - Permission not granted: [03](../session-artifacts/2026-12-04-diary-reminder-03-blocked.png)
  - Turned on today (4 Dec) with no entry since: the app's log shows it scheduled for 2026-12-07 20:00 (+08:00).
- Debug launch arguments for next time: `-debug.provisionalNotifications YES` (provisional permission, no prompt) and `-debug.diaryReminderSeconds 10`.

## Not checked
- The notification on screen and its tap opening Tonight. Provisional notifications go quietly to Notification Center, and the simulator couldn't be tapped or swiped (no Accessibility permission for the terminal). Check on the phone: turn it on, set 2 days, and either wait, or use a debug build with `-debug.diaryReminderSeconds 10`.
- Tapping "Turn on" for real (the permission prompt, then the line switching to "on").
- The day menu changing the schedule (covered by the tested pure function, not by a tap).

Note: the iPhone 17 simulator was in use by another session (Quick Capture UI tests), so this work moved to "DD Screens".
