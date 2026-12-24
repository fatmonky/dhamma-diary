# Dhamma Diary on Pebble Time 2: build spec

Status: signed off by PJ (24 Dec 2026). Ready to build.

Decisions come from the Trello map "MAP: Dhamma Diary on Pebble Time 2" (https://trello.com/c/ZvZa3Yq2). Each section names its ticket. Terms follow `GLOSSARY.md`. The iPhone app's own spec is `docs/spec/v1.md`.

**How to read this:** PJ signed off the whole spec. Anything marked **[proposal]** began as the agent's way of carrying out PJ's decisions, as did the build advice and checks in sections 10 to 12. If building shows a better way, those can change; check with PJ before changing anything else.

---

## 1. What it is

A watch app that stays open in place of a watchface. It shows the time and the stone, so a stone or a check-in can be logged without taking out the phone. Today's view and tonight's passage are one press away.

- **Watch:** Pebble Time 2 only (platform `emery`, 200 × 228).
- **Phone:** iPhone with Dhamma Diary and the Pebble app.
- **Privacy:** no server, ours or anyone else's. The two apps exchange small files in a folder on the iPhone.
- **Independence:** the iPhone diary never depends on the watch. Without a phone, the watch can still log.

Out of scope: check-in reminders from the watch; writing reflections, roots or notes on the watch; other Pebble models; Android.

## 2. The face
*From: [having the stone at hand](https://trello.com/c/1J1ZwEWF).*

- Top: the time, large. Below it, the date and the day's steps ("Thu 24 Dec · 12,345 steps"). Steps come from the watch's own health data and are left out if unavailable. They are never stored or sent.
- Middle: the stone. Bottom: today's counts ("5 white   4 black"), covering the whole day from both watch and phone.
- The clock follows the watch's 12 or 24 hour setting.
- Nothing else: no battery level, no weather.
- It stays open until the wearer leaves it, including after notifications are closed.

**Touch.** Buttons always work. How touch wakes is a choice (PJ, 24 Dec 2026):
- **Always on** (default): touch the stone directly at any time.
- **Press a button first:** touch is off until any button is pressed, and off again 10 s after the last use. Small arrows around the stone show when it is on. The press of Select that wakes touch does not flip the stone.

The choice is on the watch app's settings page in the Pebble app (section 7), so the watch needs no menu. It is kept on the watch and works without the phone. The prototype's menu (battery, last logs) was for testing and is not built. If the hand checks show that "Always on" drains the battery or logs stones by accident, change the default before the public release.

**Back** on the face closes the app normally and the firmware decides what shows next: the app list if the app was opened from there, otherwise the watchface. No special handling.

## 3. Logging
*From: [the stone and the noisy/still slide](https://trello.com/c/g2YTsFNe), [the reading screens](https://trello.com/c/2F761XQa).*

| Action | Buttons | Touch (when on) |
|---|---|---|
| Flip the stone, white or black | tap Select | swipe sideways |
| Log the stone shown | hold Select 0.8 s | hold the stone 0.8 s |
| Slide towards noisy or still | hold Up or Down for 0.35 s, keep holding | hold 0.2 s, then slide |
| Note the slide | let go | let go |
| Undo | press Down | touch the Undo bar |

**The slide**
- Starts at in between (50). By touch, 80 px from the middle reaches either end. By button it moves about 45 points a second.
- **Rings:** three calm rings as the slide starts; two, one, then none towards still; four to six towards noisy, closer together and more jagged.
- **Shade:** the stone goes from white at still to black at noisy, through a dot pattern.
- **Vibration:** short pulses that get closer together towards noisy, and stop near still.
- **Words:** "Still" above the stone, "Noisy Mind" below it, in the space the stone has left.
- It records a check-in. It also logs a stone: black above 50, white below, none at exactly 50.

**After logging**
- Two short pulses, and a line such as "Noted at 20:53: fairly noisy, with a black stone." or "Logged at 20:53: white stone."
- A full-width brown Undo bar for 10 s. While it shows, Down undoes on the press and cannot start a slide.
- A notification covering the app cancels a slide in progress and records nothing.

## 4. Reading screens
*From: [today's view and tonight's passage](https://trello.com/c/2F761XQa), [what syncs](https://trello.com/c/OuKNih1a), [what the iPhone app shows](https://trello.com/c/8E9hRcwx).*

- **Today:** tap Up, or swipe down quickly. **Tonight's passage:** tap Down, or swipe up quickly.
- Back, a sideways swipe or the opposite direction returns to the face. From the passage, Up returns once the text is at its top.
- Today returns by itself after 20 s without use, the passage after 90 s. Both show the time at the top.

**Today**
- The phone's chart: check-ins as mini stones by time and noise, shaded from white to black. Below it, "n white   n black" (all stones) and "Stillest 16:31, noisiest 12:13".
- With one check-in: "1 check-in today". With none: "No check-ins yet today".
- **[proposal]** The axis runs from 6:00 to midnight, as in the prototype; earlier and later check-ins sit at the edges. "Noisy" and "Still" are drawn over the mini stones, so a busy morning can't hide them.

**Tonight's passage**
- The passage reference at the top. Then the excerpt the phone's passage widget shows, a thin brown line, and the question. Both are size 28, the question in bold.
- Up and Down scroll by whole lines; a finger drags. An arrow shows there is more.
- Available all day. It changes at 3am.

**Messages** (only on these two screens; logging always works)

| Situation | Today | Passage |
|---|---|---|
| Never connected, or the switch is off on the phone | "To connect: Dhamma Diary on iPhone › About › Pebble watch" | the same, if no passage is stored |
| The Pebble app has lost access to the folder | "Choose the folder again in the Pebble app" | the same, if no passage is stored |
| The watch hasn't been able to read from the phone for an hour | "Phone's logs up to 09:06", or "Nothing from the phone yet today" | nothing |
| As above, with logs waiting to be sent | adds "3 waiting" | nothing |
| Connected, but no passage is stored for today | nothing | "Open Dhamma Diary on your iPhone for tonight's passage" |

Not having opened Dhamma Diary for a while is not a problem worth a message: it usually means nothing is missing. Widget and Siri logs may be missing until it is next opened (accepted).

**[proposal]** Opening Today starts a read. The "Phone's logs up to" line appears only if that read fails or takes over 3 s.

## 5. Sync: the rules
*From: [go or no-go](https://trello.com/c/EMw9xTyE), [what syncs](https://trello.com/c/OuKNih1a).*

1. **Undo first.** A log leaves the watch only after its 10 s Undo has passed. An undone log never reaches the phone.
2. **The phone wins** once it has saved a log. Later edits and deletions on the phone show on the watch at its next read. The watch can never change or delete anything in the diary.
3. **The watch keeps its copy** until the diary has actually saved the log, and sends it again if the folder is lost first. If the watch is full, it says so and refuses new logs. It never overwrites old ones.
4. **Late logs** keep the exact moment they were made and join that day, however late they arrive.
5. **Days** follow the phone's current time zone and the 3am rule, as for logs made on the phone.
6. **Never in the folder:** journal entries, notes, roots.

Watch logs enter the diary only when Dhamma Diary is opened, and changes made on the phone reach the watch only after that.

## 6. Sync: how it works **[proposal, whole section]**

**Route:** watch app → its JavaScript in the Pebble app → the watch app's own plugin → a folder the user picked → Dhamma Diary, and back. Tested on PJ's phone and watch ([results](https://trello.com/c/yjhXi10W)).

### 6.1 The folder
Dhamma Diary's Documents folder. Each file has one writer, because the two apps cannot lock files against each other.

| File | Written by | Deleted by |
|---|---|---|
| `About this folder.txt` | Dhamma Diary | Dhamma Diary (switch off) |
| `diary.json` | Dhamma Diary | Dhamma Diary (switch off) |
| `log-<id>.json`, one per log | plugin | Dhamma Diary, after saving |
| `watch.json` | plugin | Dhamma Diary (switch off) |

**`diary.json`**
- `format`: 1. `writtenAt`.
- `day`: today's reflection day ("2026-12-24").
- `stones`: today's, each with time and colour. `checks`: today's, each with time and noise 0–100.
- `saved`: IDs of watch logs saved in the last 30 days, including any whose stone has since been deleted, and any older one that was sent again.
- `passages`: the next 30 days, each with its day, reference, excerpt and question.

**`log-<id>.json`:** `format`, `id`, `time`, and either `stone` ("white" or "black") or `noise` (0–100). A slide is one record; the diary works out its stone.

**`watch.json`:** `lastSeen`, for the status line on the phone. The plugin updates it on every successful read.

Times are whole seconds since 1970, UTC. Both sides ignore fields they don't know. A file that can't be read is left alone and tried again, never deleted.

### 6.2 The watch
- Each log gets a random 128-bit ID when it is made, and is saved on the watch at once. If the app closes during the Undo time, the log is sent the next time the app opens.
- It sends one log at a time. The plugin writes the file, reads it back, and only then confirms.
- It reads `diary.json` when the app opens, on the first press or touch after a minute or more without use, when Today or the passage opens, and after sending a log. The last good copy is kept on the watch.
- The plugin sends the watch the passages only when they have changed, in pieces that fit a watch message.
- A log is dropped once its ID is in `saved`. If a sent log is neither in `saved` nor still a file in the folder, it is sent again.
- **Today** is `diary.json` plus the watch's own logs whose IDs aren't in `saved`. If `day` isn't the watch's current reflection day, the phone's part counts as empty.
- **If `diary.json` is missing, the plugin writes nothing** and the watch shows the "To connect" message. This is what keeps the folder empty while the switch is off. Logs wait on the watch.
- The plugin can tell "folder access lost" (Pebble reports permission denied or not found for the folder itself) from "phone out of reach" (the watch gets no answer).
- If saving a log fails because the watch is full: "Watch full. Open Dhamma Diary on your iPhone.", and nothing is logged.

### 6.3 The iPhone app
- **When active,** with the switch on, in this order:
  1. Read all `log-*.json` files.
  2. Save new ones to the diary in one go: a stone; or a check-in with its stone, or without one at exactly 50. Check-ins are saved as not prompted.
  3. Remember their IDs for good, so a log can never be imported twice, even if its stone was deleted.
  4. Write `diary.json`.
  5. Delete the log files.
- This order means a crash at any point can repeat a step but not lose or double a log. IDs must be saved in the same store and the same save as the stones, so this needs a small new model and a schema version (`AGENTS.md`).
- It also rewrites `diary.json` after any change to today's stones or check-ins, and on going to the background.
- The import is separate from `WidgetLogQueue`, but runs at the same moment and refreshes the same views.
- Watch logs are ordinary stones and check-ins afterwards, with no label.
- `project.yml`: turn on `UIFileSharingEnabled` and `LSSupportsOpeningDocumentsInPlace`. The database stays in Application Support, out of sight.

## 7. The iPhone app: what the user sees
*From: [what the iPhone app shows and asks for](https://trello.com/c/8E9hRcwx).*

- **About** gets one quiet "Pebble watch" row near the bottom, opening its own page. It isn't mentioned in onboarding or anywhere else.
- **The page** has a switch, **off by default**. When on, it shows:
  - "Watch last in touch: today, 14:05" (nothing until the first contact).
  - The setup steps, and a link to the watch app.
  - "Stones and check-ins from your watch are added when you open Dhamma Diary."
- **Turning it off** first saves any logs waiting in the folder, then deletes all its files.
- No alerts, no badges, no message when logs arrive.

**Setup steps [proposal for the wording]**
1. Install Dhamma Diary on your watch from the Pebble app. *(link)*
2. In the Pebble app, open Dhamma Diary's settings and tap **Choose folder**.
3. Go to On My iPhone › Dhamma Diary, then tap **Open**.

**The watch app's settings page** (inside the Pebble app)
- "Touch": Always on, or Press a button first (section 2).
- A button, "Choose folder". After a correct pick: "Connected". The picked folder may be named "Documents", so don't show its name.
- If a file is picked: "That's a file. Choose the Dhamma Diary folder itself, then tap Open."
- **[proposal]** If a folder without `diary.json` is picked: "That isn't the Dhamma Diary folder, or Pebble watch is off in Dhamma Diary › About."

**"About this folder.txt":** "Dhamma Diary uses these files to talk to your Pebble watch. They never contain your journal. If you delete them, the app makes them again."

**Pebble's own permission screen** (from its source code, not yet seen on a phone): "Read & write to files in device storage you permit". Our stated reason **[proposal]**: "To exchange stones, check-ins and passages with Dhamma Diary on this iPhone".

## 8. Privacy
Privacy label stays "Data Not Collected". Add this section to `docs/privacy-policy.md`:

> **Pebble watch (optional).** If you turn this on in About, Dhamma Diary keeps a small folder on your iPhone, which you choose once in the Pebble app. It holds today's stones and check-ins, the next 30 days of passages and questions, and anything you log on the watch until Dhamma Diary saves it. It never holds your journal entries, or the notes and roots on your stones. The Pebble app passes this between the folder and your watch, where it is also stored. None of it is sent to us, and our watch app doesn't ask for internet access. You can see the folder in the Files app, and turning the setting off deletes its files. The watch also shows its own step count, which Dhamma Diary doesn't keep. The Pebble app has its own privacy policy.

Lines to adjust so they stay true **[proposal for the wording]**:
- "We do not share any data with third parties" becomes "We do not share any data with third parties. If you turn on Pebble watch, the Pebble app can read the small folder described below."
- "This data lives entirely on your device and is never transmitted anywhere" becomes "This data stays on your device, apart from what you choose to share with your own Pebble watch (below)."
- App Store description: "Everything stays on your phone" gains "(and your Pebble watch, if you connect one)".

The watch app declares only `ReadFiles` and `WriteFiles`, plus the `health` and `configurable` capabilities. It must not declare internet or local network access.

## 9. Publishing
*From: [what the iPhone app shows and asks for](https://trello.com/c/8E9hRcwx).*

- **iPhone changes** go to every user, with the switch off.
- **Order:** PJ tries both (TestFlight and an Unlisted watch app) for about two weeks. Then the App Store update and the public watch listing come out together.
- **Pebble store:** name "Dhamma Diary"; a simple stone icon based on the iPhone app's; category Daily **[proposal]**. The description says it needs a Pebble Time 2, and an iPhone with Dhamma Diary for syncing and passages.
- Choose Unlisted in the dashboard when submitting: `pebble publish` always starts as Listed, and there is no review, so it is public at once. Unlisted apps install from a direct link ([visibility table](https://developer.repebble.com/guides/appstore-publishing/publishing-an-app/)).

## 10. Building it

**Where:** `pebble/` in this repo. C for the watch app, JavaScript for the bridge and plugin, SDK 4.44. A new app ID, not a prototype's.

**Start from the prototypes, but write it properly.** They are throwaway and never merged:
- Look, timings and gestures: `pebble/stone-reading/` on `prototype/pebble-reading-screens`. Where this spec gives no number, use its number.
- Folder access and the settings page: `pebble/folder-test/` on `prototype/pebble-folder-test`.
- Research: `research/pebble-sync-routes` and `research/pebble-time-2-platform`.

**Order [proposal]**, each step usable and checked before the next:
1. **Watch app alone:** face, logging, Undo, Today from its own logs, storage.
2. **iPhone folder and import:** the switch, `diary.json`, the importer, with tests. Try it with hand-made log files.
3. **Plugin and bridge:** sending, reading, resending, settings page.
4. **Joining up:** whole-day Today, passages, every message in section 4.
5. **About page, privacy policy, `AGENTS.md`** (important files, build commands), a line in `v1.md` section 1, which says there is no sync.
6. **Icon, listing, trial.**

Follow `AGENTS.md`'s completion workflow at each step.

**Tests that must exist**
- iPhone: a slide becomes a check-in and a stone; exactly 50 makes no stone; the same log twice is saved once; a resent log whose stone was deleted stays deleted; late logs land on their own day; an unreadable file is left alone; stopping after each import step loses and doubles nothing; switch off leaves the folder empty; no entry, note or root ever appears in `diary.json`; 30 days of passages match `PassageSequence`, including when the set wraps around.
- Plugin: file written, read back, confirmed; nothing written without `diary.json`; each error gives the right message.
- Watch, scripted in the emulator: the prototype's touch, guard and Undo cases; a log undone within 10 s is never sent; closing during Undo still sends; a new day at 3am.

## 11. Hand checks on a real watch and iPhone

**Can be tried now with the prototype**
- Battery over a full day with touch always on, and with "Press a button first", compared with a normal watchface.
- Logs PJ didn't make, over a few days with touch always on.
- Undo by touch and with Down.
- Reading everything in daylight, and scrolling the passage with a finger.
- Steps show, and match the watch's own count.
- What shows after using another app.

**With the real app**
- With the switch off, Dhamma Diary doesn't appear in the Files app. One developer reports that an empty folder stays hidden; Apple's documents weren't found to say so. If it does appear, it is empty and harmless.
- The wording of Pebble's permission screens.
- Log with the phone in another room, then come back: nothing lost or doubled.
- Edit and delete a watch log on the phone: the watch follows after the next read.
- Log just before and just after 3am.
- Change time zone.
- Delete and reinstall each app: which message shows, and is anything unsaved sent again?
- Swipe the Pebble app away: does sync stop, and does it recover when Pebble is opened?
- An update from the App Store or TestFlight keeps folder access (tested so far only with a developer build).

## 12. Known limits (accepted)
- Deleting the watch app deletes any logs the diary hasn't saved.
- The folder must be chosen once, and probably again after reinstalling either app.
- Pebble's plugin system is new and may change. If sync stops, the diary is unaffected and logs wait on the watch. The fallback to look into is a direct connection on the phone while both apps are open, never a server.
- Apps can't set vibration strength, so the slide uses pulse spacing instead. Asking Core Devices to open this up is PJ's choice.
- Select can't open Pebble's app list from inside an app.
