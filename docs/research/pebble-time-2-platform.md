# Pebble Time 2: what the platform allows

Research for a Dhamma Diary watch app, 23 December 2026. No app code was written, and nothing was run on a watch or in the emulator.

**Versions checked:** SDK 4.44 (4 November 2026, [the newest the SDK server offers](https://sdk.repebble.com/v1/files/sdk-core/latest)), PebbleOS v4.48.3 (14 December 2026, [the newest 4.48 release](https://github.com/coredevices/PebbleOS/releases/tag/v4.48.3)), PebbleOS `main` at [`92105ca`](https://github.com/coredevices/PebbleOS/commit/92105cae52ede15ee935fdd652ab5f4e23220be5), and pebble-tool 5.5.1.

**How to read this:** plain statements with a link were read in the documentation or the source. **Inferred** marks my own reasoning or arithmetic. **Needs a watch** marks what neither can settle.

## Summary

The watch app is possible. The gestures, the button version, the small view of the day and the passage screen all have what they need in the released C SDK. Three things differ from the phone:

1. **Vibration strength can't be set by an app.** Apps get on/off patterns only. A buzz that strengthens towards noisy has to become a buzz that gets *denser*, or a few distinct pulses.
2. **There are four real greys**, black and white included. In-between shades of the big stone need a dot pattern (dithering) that we draw ourselves. The mini stones are probably too small for that and should use the four greys.
3. **The screen refreshes about 30 times a second at best** (inferred). Particle noise has to be coarse and simple.

Text, storage and publishing are easy. All 156 lines and questions fit, the system font has every letter they use, an app may store 1 MB, and the store has no review queue.

Recommendations: write it in **C**, use the **raw touch events** instead of the ready-made gesture recognizers, and settle the feel of the buzz on a real watch before fixing the design.

## Touch

- **API.** `touch_service_subscribe()` delivers `TouchEvent_Touchdown`, `TouchEvent_PositionUpdate` and `TouchEvent_Liftoff`, each with x and y in screen pixels ([Touch guide](https://developer.repebble.com/guides/events-and-services/touch/)).
- **Recognizers.** Tap, pan (one axis) and swipe are available ([Touch guide](https://developer.repebble.com/guides/events-and-services/touch/)). There is no press-and-hold recognizer in that list.
  - A pan starts after more than 10 px ([pan.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/ui/recognizer/pan.c#L20)).
  - The swipe limits are 30 px minimum and 300 ms maximum ([swipe.h](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/ui/recognizer/swipe.h#L23-L28)).
- **A still finger sends nothing.** Position updates are sent only when the position changes ([touch.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/services/touch/touch.c#L305)). The 0.8 s hold therefore needs our own timer (inferred).
- **Watchapps only.** Watchfaces get no touch ([Touch guide](https://developer.repebble.com/guides/events-and-services/touch/)).
- **Versions.** Raw touch reached apps in [SDK 4.9.169](https://developer.repebble.com/sdk/changelogs/4.9.169/). Recognizers came in [SDK 4.33](https://developer.repebble.com/sdk/changelogs/4.33/), and adding them could crash until [firmware 4.33.2](https://developer.repebble.com/sdk/changelogs/4.33.1/).
- **Sample rate: not documented.** The driver forwards a sample each time the touch chip (a CST816) signals one, with no rate stated ([driver](https://github.com/coredevices/PebbleOS/blob/v4.48.3/drivers/input/touch/cst816/cst816.c)). **Needs a watch.**

### Conflicts with the system's gestures

- Third-party apps are left out of system touch navigation unless they call `app_touch_navigation_enable(true)` ([Touch guide](https://developer.repebble.com/guides/events-and-services/touch/)). Swiping right in our app then does *not* go back, so sideways swipes are free for flipping the stone (inferred).
- With a raw subscription, the system also stops turning touches into button presses for the app ([touch_nav.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/ui/recognizer/touch_nav.c#L637)).
- **A gap in the guide.** Recognizers are fed by the same dispatcher as touch navigation, which is installed only for apps that opt in ([app_state.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/process_state/app_state/app_state.c#L280-L290), [touch_nav.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/ui/recognizer/touch_nav.c#L628)). Inferred: a recognizer needs both `app_touch_navigation_enable(true)` and `window_set_touch_bridge_disabled(window, true)`. The guide's recognizer section mentions only the second. Raw events avoid the question.
- **A notification can interrupt a slide.** While one is on top, touch events are withheld from the app ([event_loop.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/kernel/event_loop.c#L350-L357)). The app may never see the finger lift, so losing focus must cancel the slide and record nothing (inferred).
- **A palm ends a touch.** The driver reports a detected palm as no contact ([driver](https://github.com/coredevices/PebbleOS/blob/v4.48.3/drivers/input/touch/cst816/cst816.c#L402)), and the system turns the light off ([event_loop.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/kernel/event_loop.c#L369)). Whether a thumb pressed flat counts as a palm **needs a watch**.

### The wearer's touch setting

Touch can be turned off in Settings → Display → Touch. `touch_service_is_enabled()` reports this and should be checked each time the window appears ([Touch guide](https://developer.repebble.com/guides/events-and-services/touch/)). Everything must work with buttons alone.

## Buttons

- **Up, Select and Down** support single clicks, repeating clicks, multiple clicks, long clicks (separate press and release handlers) and raw press/release ([Buttons guide](https://developer.repebble.com/guides/events-and-services/buttons/)).
- Repeats begin after 400 ms, then follow the interval we choose ([click.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/ui/click.c#L16)). For a smooth slide from the first moment, use raw press/release with our own timer (inferred).
- **Back** can take a single or multiple click handler. Long, repeating and raw handlers are refused ([window.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/ui/window.c#L300-L385)). Holding it for 1.5 s force-quits the app ([event_loop.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/kernel/event_loop.c#L78)). Leave Back to mean "leave" or "cancel".

## Vibration

- **Released API.** Short, long and double pulses, custom patterns and cancel. A pattern is a list of on and off times, each up to 10 seconds ([Vibes reference](https://developer.repebble.com/docs/c/User_Interface/Vibes/)). A queue holds up to 256 steps ([Kconfig](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/services/vibe_pattern/Kconfig#L11-L13)).
- **No strength control.** The firmware has a function that takes a strength for each step ([vibes.h](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/ui/vibes.h#L108-L113)), but it is not on the [list of functions given to apps](https://github.com/coredevices/PebbleOS/blob/v4.48.3/tools/generate_native_sdk/exported_symbols.json), nor in the SDK 4.44 header. It is not on the list in `main` either. The [February 2026 commit](https://github.com/coredevices/PebbleOS/commit/03a8ac0c3) that added it says it was meant for the public SDK but didn't touch that list, so this looks like an oversight that a small upstream fix could cure (inferred).
- **The wearer sets the strength.** Low, Medium and High are 40, 60 and 100% ([vibe_intensity.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/services/vibes/vibe_intensity.c#L10-L21)).
- **Continuous buzz: yes, at one strength.** One long step does it. A new pattern is ignored while one is playing ([service.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/services/vibe_pattern/service.c#L344)), so a change means cancel and restart, with a short gap (inferred).
- **How fine the pulses can be.** The motor is a linear one that resonates at 240 Hz ([obelix.dtsi](https://github.com/coredevices/PebbleOS/blob/v4.48.3/boards/obelix/obelix.dtsi#L196)). The developers note that under three cycles it "has barely started to move" ([commit](https://github.com/coredevices/PebbleOS/commit/010246462)). Three cycles are about 12.5 ms, so pulses shorter than about 15 ms are probably not worth trying (inferred).
- **Weaker since firmware 4.38.** The motor is now held to its rated voltage, on this watch too ([commit](https://github.com/coredevices/PebbleOS/commit/f7167f7f1)). One owner of the related Round 2 calls it very weak ([forum](https://forum.repebble.com/t/2226)); that is one person's report on another model.
- **Quiet Time.** I found no Quiet Time check in the [vibration service](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/services/vibe_pattern/service.c). The app should ask `quiet_time_is_active()` and decide for itself.
- **Coming, but not for apps yet.** After 4.48.3, `main` gained ticks, clicks and a held vibration whose strength can follow a gesture, which is just what the slide wants. The commit says these are "not exported to apps" ([commit](https://github.com/coredevices/PebbleOS/commit/573e2d6d8)). Asking Core Devices to export them would be worthwhile.

## Display

- **Size and colour.** 200 × 228 pixels, 64 colours, 1.5 inches, 202 pixels per inch ([hardware table](https://developer.repebble.com/guides/tools-and-resources/hardware-information/)).
- **Greys.** Each pixel has two bits per colour ([Framebuffer guide](https://developer.repebble.com/guides/graphics-and-animations/framebuffer-graphics/)). Equal red, green and blue gives exactly four: black, `#555555`, `#AAAAAA` and white (inferred; the SDK names the middle two dark and light gray).
- **Dithering.** The firmware's automatic grey patterns are compiled only for black-and-white watches ([graphics_private_raw.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/graphics/graphics_private_raw.c#L37)). We can draw our own, because an app may write pixels directly, which is also much faster than the drawing calls ([Framebuffer guide](https://developer.repebble.com/guides/graphics-and-animations/framebuffer-graphics/)). A 2 × 2 pattern between neighbouring greys gives 13 steps from black to white (inferred).
- **Frame rate.** The system's animations run at a 33 ms interval ([Kconfig.platform](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/Kconfig.platform#L147-L157)). From the panel's timing ([obelix.dtsi](https://github.com/coredevices/PebbleOS/blob/v4.48.3/boards/obelix/obelix.dtsi#L43-L53), [lcdc.c](https://github.com/coredevices/PebbleOS/blob/v4.48.3/drivers/display/sf32lb/lcdc.c#L54-L70)) I work out about 32.6 ms per refresh, so **about 30 frames a second at most** (inferred). As a check, the same sum gives the 47 ms the developers reported for the Round 2 with its settings at that time.
- **Small changes aren't faster.** Updating a few rows takes as long as a full frame ([commit](https://github.com/coredevices/PebbleOS/commit/c5e3aa6f2)). A speed-up was tried and [taken out again](https://github.com/coredevices/PebbleOS/commit/cdecca9ba) because it could freeze the screen.
- **Backlight.**
  - A touch lights the screen for the usual time only, so a still finger can't hold it on; movement renews it. A held button keeps it on ([light service](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/services/light/service.c#L641-L702)).
  - `light_enable(true)` forces it on at a battery cost, and the light can be tinted ([Light guide](https://developer.repebble.com/guides/events-and-services/light/)).
  - The screen is reflective, so dark greys may be hard to tell apart in dim light. **Needs a watch.**

## Memory, resources and storage

| Limit | Value | Source |
| --- | --- | --- |
| Code plus working memory | 128 KB (over 64 KB of code and static data needs firmware 4.40) | [hardware table](https://developer.repebble.com/guides/tools-and-resources/hardware-information/), [SDK 4.44](https://developer.repebble.com/sdk/changelogs/4.44/) |
| Resources (fonts, text, images) | 256 KB for the store; 1 MB platform maximum | [Kconfig.platform](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/Kconfig.platform#L111-L117) |
| Saved data | 1 MB per app, at most 256 bytes per value | [Storage guide](https://developer.repebble.com/guides/events-and-services/persistent-storage/) |

- **The passages fit.** The lines and questions are 27,112 bytes, about a tenth of the store limit. They can sit in one raw resource file with an index, loading one passage at a time (inferred).
- **Logs can be kept for years.** At 8 bytes an entry and 50 entries a day, a year is about 146 KB, so 1 MB holds roughly six years after allowing for overhead (inferred). Pack about 30 entries into each value.
- **Deleting the app deletes its data**; updating keeps it. Heavy use can cause short pauses ([Storage guide](https://developer.repebble.com/guides/events-and-services/persistent-storage/)). Save after the finger lifts, not during the slide (inferred).

## Fonts

- **Sizes.** The general text font, Gothic, comes in 14, 18, 24 and 28, regular and bold ([System fonts](https://developer.repebble.com/guides/app-resources/system-fonts/)).
- **Letters.** I read the [font files](https://github.com/coredevices/PebbleOS/tree/v4.48.3/resources/normal/base/pbf) and compared them with `passages.json`:
  - Gothic 14–28 has ā, ī, curly quotes and dashes. It lacks **ḍ ṅ ṇ ṭ**, which would normally show as a box ([fallback code](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/graphics/text_resources.c#L806-L813)). An installed language pack might supply them.
  - **None of the 156 highlight lines or questions uses those four.** They appear only in 19 sutta titles, such as "Kuṇḍaliya".
  - So the planned passage screen works with the system font. Showing titles would need a custom font.
  - The system's larger serif, Droid Serif 28 Bold, lacks ā, ī, curly quotes and dashes, so it can't be used.
- **Custom font.** A `.ttf` is converted at build time and can be cut down to the letters needed; 48 is the largest recommended size ([Fonts guide](https://developer.repebble.com/guides/app-resources/fonts/)). Gothic 24, with 371 characters, is 9,285 bytes, so a serif with about 90 characters should cost only a few KB per size (inferred).
- **Fit.** Wrapping every passage at 184 px wide with the real letter widths (inferred; exact line spacing not checked):

| Font | Longest line | Longest question | Line and question on one 212 px screen |
| --- | --- | --- | --- |
| Gothic 18 | 4 rows | 7 rows | all 156 |
| Gothic 18 Bold | 5 rows | 8 rows | all 156 |
| Gothic 24 | 5 rows | 8 rows | 113 of 156 |
| Gothic 28 | 7 rows | 12 rows | 14 of 156 |

At Gothic 24, the line and the question each fit a screen of their own. Two pages at 24, or one scrolling page, would read better than one page at 18.

## Quick ways to open the app

- **Quick Launch.** The wearer can assign an app to holding any of the four buttons on the watchface, or to tapping Up or Down ([settings source](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/apps/system/settings/quick_launch.c#L30-L68)). There is also a Back + Up combination ([SDK 4.9.148](https://developer.repebble.com/sdk/changelogs/4.9.148/)). The app can see which button and action opened it ([SDK 4.17](https://developer.repebble.com/sdk/changelogs/4.17/)).
- **App glance.** A line of text and an icon beside the app in the launcher, set by the app ([App Glance guide](https://developer.repebble.com/guides/user-interfaces/appglance-c/)). A quiet "Noted at 20:53" would fit there.
- **Timeline pins.** Only local pins, made by the app's JavaScript on the phone ([Local pins](https://developer.repebble.com/guides/pebble-timeline/timeline-local-pins/)). Not needed here.
- **Wakeups.** An app can schedule its own opening ([Wakeups guide](https://developer.repebble.com/guides/events-and-services/wakeups/)). That would act as a reminder, which the project rules don't allow without a request.
- **From the watchface.** A watchface receives neither buttons nor touch ([hardware page](https://developer.repebble.com/guides/tools-and-resources/hardware-information/)), so this must be an app.

## Languages

| | C | Alloy (JavaScript on the watch, built on Moddable) |
| --- | --- | --- |
| Watches | all | Time 2 and Round 2 only ([hardware page](https://developer.repebble.com/guides/tools-and-resources/hardware-information/)) |
| Touch | raw events and recognizers | [raw points](https://developer.repebble.com/guides/alloy/sensors-and-input/) |
| Buttons | all click types | [the same types](https://developer.repebble.com/guides/alloy/sensors-and-input/) since SDK 4.33 |
| Vibration | patterns | [patterns](https://developer.repebble.com/guides/alloy/vibration/), no strength either |
| Memory | the full 128 KB | shares it with a JavaScript engine that takes [32 KB by default](https://developer.repebble.com/guides/alloy/reference/) |
| Compatibility | needs firmware that has the functions it uses (inferred) | apps built with SDK 4.33 need [firmware 4.32 or later](https://developer.repebble.com/sdk/changelogs/4.33/) |

**C suits this app better** (inferred). The slide rewrites most of the screen at up to 30 frames a second, and direct pixel access is the main tool for shades and noise. Alloy would be pleasanter for the passage screen, but gains nothing for the stone. Rocky.js, the older JavaScript option, [has been removed](https://developer.repebble.com/guides/alloy/).

Phone-side JavaScript (PebbleKit JS) is separate and works with either.

## Emulator and tools

- **It emulates this watch.** `pebble install --emulator emery` runs it ([Pebble tool guide](https://developer.repebble.com/guides/tools-and-resources/pebble-tool/)).
- **The mouse acts as a finger**, including dragging with the button held ([emulator source](https://github.com/coredevices/qemu/blob/fc9148d595ccb9bc060a6b444c80697682546370/hw/misc/pebble_touch.c)).
- **Scripted buttons, not touch.** `pebble emu-button push` and `release` can hold a button. I found no touch command in pebble-tool 5.5.1. The firmware's own `pbl` tool can [tap and swipe](https://github.com/coredevices/PebbleOS/blob/v4.48.3/docs/pbl/emulator.md), but belongs to the firmware's source tree.
- **It can't show** vibration, real screen speed, the look of the greys or battery use. The firmware docs say to [use a watch for hardware behaviour](https://github.com/coredevices/PebbleOS/blob/v4.48.3/docs/development/emulation/index.md).
- **Installing on a Mac** ([SDK page](https://developer.repebble.com/sdk/)):

  ```bash
  brew install node libpng
  uv tool install pebble-tool
  pebble sdk install latest
  ```

  It needs Python 3.10 to 3.13; 3.14 isn't supported yet. There is a separate Apple silicon download of about 185 MB. I unpacked it: the compiler and emulator are both native arm64, and the emulator asks for macOS 26 or later. I didn't run them.
- **No install at all:** [CloudPebble](https://cloudpebble.repebble.com) builds in a browser.

## Publishing

From [Preparing a submission](https://developer.repebble.com/guides/appstore-publishing/preparing-a-submission/) and [Publishing an app](https://developer.repebble.com/guides/appstore-publishing/publishing-an-app/):

- A free-standing `.pbw` file of at most 4.4 MB, built with a released SDK, with its own UUID and an unused version number.
- Name, description and a category: Daily, Tools & Utilities, Notifications, Remotes, Health & Fitness, or Games. **Daily** looks right.
- Up to five screenshots at exactly 200 × 228. They are optional in the dashboard, but a new app sent by an unattended `pebble publish` needs at least one.
- Icons of 80 × 80 and 144 × 144 are optional; the store makes them if missing.
- Sign in with Google, GitHub or Apple.
- **No review queue: an app is live as soon as it's submitted.** New apps start as Listed. In the dashboard, choose Unlisted at submission for a private trial; `pebble publish` always starts as Listed.
- The app must follow the store's [legal agreements](https://developer.repebble.com/legal/).

## What this means for the stone and slide

### Carries over as it is

- **Press, slide, release**, with the stone following the finger. Raw touch gives every step.
- **Swipe sideways to flip.** No system gesture competes, as long as the app doesn't opt in to touch navigation.
- **Hold 0.8 s to log.** Our own timer for touch; a long click on Select for buttons.
- **The same choice between them:** more than 10 px up or down during the hold makes it a check-in.
- **The words, "Noted at…" and Undo**, and the 3am day, are ordinary app logic.
- **The passage screen**, with the system font.

### Needs a substitute

| On the phone | On the watch |
| --- | --- |
| Buzz strengthens smoothly towards noisy | Pulses get closer together towards noisy, nearly continuous at the top, silent at still. Change in about five steps, not on every movement, to avoid gaps. Simpler fallback: one short pulse on crossing each step |
| Stone's shade moves through smooth greys | Four greys with a dot pattern between them on the big stone |
| Mini stones in any grey | The four greys only, with a rim so black shows on black |
| Fine particle noise, up to 50% opaque | Coarse dots written straight to the screen, more of them towards noisy. Nothing is see-through, so keep dots clear of the stone and words |
| Travel of 27% of the height up, 14% down | The same shares are only about 62 px and 32 px. Use more of the screen, perhaps 80 px each way |
| Finger beside or on the stone | The finger hides much of a 1.5 inch screen, so put the word at the far edge, away from the finger |

**A button version to try** (a suggestion, not something the platform fixes):

- **Select:** tap flips the stone; hold 0.8 s logs it.
- **Up or Down:** press and hold slides towards noisy or still, and letting go records it. Raw press and release makes this the same gesture as touch.
- **Back:** cancels a slide, otherwise leaves.
- A brief tap on Up or Down should record nothing, so a stray press doesn't log a stone. The passage and day view then need their own way in, such as a small menu or a tap on Up or Down.

### Only a real watch can tell

1. Whether denser pulses feel like "noisier", or just like a rattle, and whether they can be felt at the Low setting.
2. The shortest useful pulse, and how noticeable the gap is when the pattern changes.
3. How often touch positions arrive, and how far the stone lags behind the finger.
4. The real frame rate with noise covering the screen.
5. Whether dithered greys look like stone or like a pattern, in sunlight, indoors and under the backlight.
6. Whether a thumb resting on the stone is taken for a palm.
7. Whether the light goes out during a still hold.
8. Battery cost of touch, buzz and light together.

A small throwaway test app with a slide, three or four pulse patterns and two dither patterns would answer the first seven in one sitting.

## Still open

- **The next SDK.** Nothing found gives a date or says whether vibration strength will be opened to apps.
- **Which firmware watches are being offered.** 4.48.3 is released on GitHub, but I couldn't confirm that the phone app offers it to every Pebble Time 2. The app should check features as it runs. SDK 4.44's own features don't matter here, apart from the 4.40 minimum if the app passes 64 KB.
- **Sending logs to the phone app** was outside this question and needs its own research.
