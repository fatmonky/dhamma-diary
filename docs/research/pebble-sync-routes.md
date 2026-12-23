# Pebble Time 2 to Dhamma Diary: sync routes without a server

Researched 23 Dec 2026. Nothing here has been tried on a watch or an iPhone.

## Answer

**Yes, there is a promising two-way route with no server: a shared folder.** Since October 2026 the Pebble iPhone app has let a watch app's phone-side JavaScript read and write a folder the user picks once. Dhamma Diary can offer its own Documents folder. The watch app drops log files in it; Dhamma Diary leaves a small "today" file there for the watch. After setup there is nothing to tap on the phone, and Dhamma Diary need not be open while logging.

Every piece is documented or visible in the source of the Pebble app now on the App Store. The whole chain is unproven until it runs on a real iPhone and watch.

**PebbleKit iOS is still discontinued.** It has no iOS successor in the source, and newer watch firmware also refuses the direct Bluetooth connection it used.

## Ranking

| # | Route | Watch → phone | Phone → watch | What the user does | Evidence |
|---|---|---|---|---|---|
| 1 | **Shared folder** through a Pebble plugin | Yes | Yes | One-time folder pick and permission. Then nothing | Documented, and in source |
| 2 | **Local connection** (`localhost`) from Pebble JavaScript to Dhamma Diary | Yes | Yes | Both apps running: Dhamma Diary on screen, watch app open. One automation could open the watch app | Parts documented and in source; combination inferred |
| 3 | **`pebblejs://close#…` link** from Dhamma Diary | No | Yes | Tap in Dhamma Diary while the watch app is open; jumps to the Pebble app | In source; not documented for this use |
| 4 | **Settings page and web link** | Yes | With route 3 | Several taps each time | Parts documented; combination inferred |
| 5 | **Shortcuts, timeline pins, notifications** | No practical way | Display only: the watch app can't read it | Build a shortcut | Documented or in source |
| 6 | **Developer Connection** (port 9000) | Yes | Yes | Turn on a developer setting; both apps running | In source; unsuitable for normal use |
| – | PebbleKit iOS, direct Bluetooth, Data Logging, Health, Calendar, Reminders | No | No, or display only | – | Ruled out below |

**Recommendation:** test route 1 first. Keep route 2 as the fallback. They can share the same message format.

"Documented" means official docs say so. "In source" means read in the code. "Inferred" means my reasoning, not yet checked.

### Versions checked

- Pebble iPhone app **2.2.0.5**, released on the App Store 21 Dec 2026 ([App Store data](https://itunes.apple.com/lookup?id=6743771967)). Source links below use the [`2.2.0.5` tag](https://github.com/coredevices/mobileapp/tree/2.2.0.5). The old `libpebble3` repository now leads to this one.
- PebbleOS **4.48.3** ([tag](https://github.com/coredevices/PebbleOS/tree/v4.48.3)). Other release lines (4.27, 4.30) are also being updated ([releases](https://github.com/coredevices/PebbleOS/releases)). I don't know which one a given watch runs.

## Route 1: shared folder

### How it would work

1. Dhamma Diary makes its Documents folder visible in the Files app.
2. In the watch app's settings page (inside the Pebble app), the user picks that folder once.
3. **Log on the watch:** watch app → its JavaScript → its own bundled plugin → a new file in the folder. Dhamma Diary imports the files when it next becomes active, as it does for widget taps.
4. **Show the day on the watch:** Dhamma Diary keeps a `today` file with the day's logs and the date. When the watch app opens, the plugin reads the file and sends it to the watch.

### Verified

- A plugin is JavaScript that runs inside the Pebble phone app. It can ship in the same package as a watch app. Plugins need app 2.0.0 or later ([plugin guide](https://developer.repebble.com/guides/plugins/preview/)).
- The guide's [File access section](https://developer.repebble.com/guides/plugins/preview/) covers picking a folder from the settings page, keeping its ID, and writing a file later in response to an action.
- The watch app's JavaScript calls its plugin with `Pebble.invokeAction` ([same guide](https://developer.repebble.com/guides/plugins/preview/)). The iOS version includes it ([source](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/iosMain/kotlin/io/rebble/libpebblecommon/js/JSCPrivatePKJSInterface.kt#L57)).
- The iOS code opens the system [folder picker](https://github.com/coredevices/mobileapp/blob/2.2.0.5/pebble/src/iosMain/kotlin/coredevices/pebble/config/PluginFilePicker.ios.kt#L43), saves a bookmark, and [reads and writes through it](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/iosMain/kotlin/io/rebble/libpebblecommon/plugin/files/PluginFileSystem.ios.kt#L88).
- **Precedent:** Core Devices' own [Obsidian plugin](https://github.com/coredevices/pebble-apps/tree/9c5df0a812b2e76abd1fac6b7363a20ca9053c2d/obsidian) writes notes into a picked vault folder. Obsidian's help says local iPhone vaults live under [On My iPhone → Obsidian](https://help.obsidian.md/sync/switch), so this is the same pattern: one app writing into another's folder.
- Apple supports it: a picked folder gives access to everything in it, including later files, and the app can save a bookmark for its next launch. The user can withdraw access in Settings ([Apple](https://developer.apple.com/documentation/uikit/providing-access-to-directories)).
- Dhamma Diary would set [`UIFileSharingEnabled`](https://developer.apple.com/documentation/bundleresources/information-property-list/uifilesharingenabled) and [`LSSupportsOpeningDocumentsInPlace`](https://developer.apple.com/documentation/bundleresources/information-property-list/lssupportsopeningdocumentsinplace). It sets neither today.

### Limits and risks

- **The Pebble app must be alive.** The watch app's JavaScript starts when the watch app opens and stops when it closes ([docs](https://developer.repebble.com/guides/communication/using-pebblekit-js/)). A plugin runs only when called, not continuously ([docs](https://developer.repebble.com/guides/plugins/preview/)).
- **Force-quitting the Pebble app breaks sync until it is opened again.** iOS does not relaunch a force-quit app for Bluetooth. After a phone restart it can relaunch one after the first unlock, if the app opted in ([Apple QA1962](https://developer.apple.com/library/archive/qa/qa1962/_index.html)).
- **Relaunch after a restart is uncertain.** Pebble opts in for [one side of its connection](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/iosMain/kotlin/io/rebble/libpebblecommon/connection/bt/ble/transport/GattServer.ios.kt#L433). The other side is [off by default](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/commonMain/kotlin/io/rebble/libpebblecommon/LibPebbleConfig.kt#L151).
- **An "acknowledged" message is not a saved log.** The Pebble app acknowledges a watch message [before the JavaScript handles it](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/commonMain/kotlin/io/rebble/libpebblecommon/js/PKJSApp.kt#L117). Its "failed" reply also [sends an acknowledgement](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/commonMain/kotlin/io/rebble/libpebblecommon/js/PKJSApp.kt#L87). The watch must keep each log until our own "saved" reply comes back.
- **No file locking.** Pebble's code writes whole files without the file coordination [Apple asks for](https://developer.apple.com/documentation/uikit/providing-access-to-directories). Use one new file per log, named by its ID, and never have both apps write the same file.
- **The watch can show a stale day.** It sees whatever Dhamma Diary last wrote. Widget taps wait in the App Group queue until the app opens, so they would be missing until then (inferred from `WidgetLogQueue.swift`).
- **The folder is visible in Files.** The diary database is in Application Support (`DhammaDiary/Models/Schema.swift`), not Documents, so it would stay hidden. The small sync files would not.
- **Reinstalling either app probably means picking the folder again** (inferred). Pebble's code handles a [picked folder that has gone](https://github.com/coredevices/mobileapp/commit/0a4f22ce).
- **Young feature.** File access was [added on 23 Oct 2026](https://github.com/coredevices/mobileapp/commit/2b28b869) and the guide is still titled "preview".

### Privacy and review

- The watch app would need only the `ReadFiles` and `WriteFiles` permissions. Without `Internet` or `LocalNetwork`, the Pebble app [blocks its network requests](https://developer.repebble.com/guides/plugins/preview/). That suits the no-server rule.
- I found no App Store rule against this; it uses public, documented features (inferred). A reviewer may ask why Documents is shared.

## Route 2: local connection

Dhamma Diary runs a tiny listener on the phone while it is on screen. The watch app's JavaScript connects to `localhost`, hands over its logs and collects today's data in one exchange.

**Verified**
- Watch-app JavaScript has [`XMLHttpRequest` and `WebSocket` on iOS](https://developer.repebble.com/guides/communication/using-pebblekit-js/), but not `fetch`.
- The Pebble app explicitly recognises `localhost` and `127.x` addresses, and [files them under the `LocalNetwork` permission](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/commonMain/kotlin/io/rebble/libpebblecommon/plugin/PluginNetworkPolicy.kt#L37).
- Pebble's [app settings allow plain HTTP](https://github.com/coredevices/mobileapp/blob/2.2.0.5/iosApp/iosApp/Info.plist#L139).
- Apple says to close a listener when the app goes to the background, because a suspended app can't answer ([TN2277](https://developer.apple.com/library/archive/technotes/tn2277/_index.html)).

**So:** Dhamma Diary must be on screen and the watch app open. The Pebble app is normally in the background then, where [its timers stop](https://developer.repebble.com/guides/communication/using-pebblekit-js/), so the watch should start each exchange with a message.

**Removing the tap (inferred):** Shortcuts can run an automation when an app opens, [without asking](https://support.apple.com/guide/shortcuts/add-automations-apdfbdbd7123/ios). The Pebble app has a [Launch Watch App on Watch action](https://github.com/coredevices/mobileapp/blob/2.2.0.5/iosApp/iosApp/PebbleShortcuts.swift#L305). Together: opening Dhamma Diary opens the watch app, which syncs. The watch screen would visibly change.

**Local network prompt:** Apple defines a local network as [Wi-Fi or Ethernet-style interfaces](https://developer.apple.com/documentation/technotes/tn3179-understanding-local-network-privacy). Traffic within the phone should not trigger the prompt, but that is inferred.

**Reliability:** nothing survives in the connection itself, so both sides need a queue. Any app on the phone could reach the listener, so it needs a shared secret.

## Route 3: `pebblejs://close#…`

The Pebble app registers the `pebblejs` link type. When any such link opens, it passes the text after `#` to the [watch app currently running](https://github.com/coredevices/mobileapp/blob/2.2.0.5/pebble/src/commonMain/kotlin/coredevices/pebble/PebbleDeepLinkHandler.kt#L185). Dhamma Diary could use this to send the day's logs.

- Phone to watch only. It brings the Pebble app to the front.
- If no watch app is running, the data is dropped. If another one is running, that one gets it.
- This link is documented only for [settings pages](https://developer.repebble.com/guides/communication/using-pebblekit-js/), so the outside use could be closed at any time.

## Route 4: settings page and web link

- JavaScript can't open a page by itself. `Pebble.openURL` works [only when the user opens the settings page](https://developer.repebble.com/guides/communication/using-pebblekit-js/), and shows it inside the Pebble app.
- That page can call `Pebble.openUrl`, which asks the user and then opens a link. It accepts [only web links](https://github.com/coredevices/mobileapp/blob/2.2.0.5/pebble/src/commonMain/kotlin/coredevices/pebble/config/ConfigPageBridge.kt#L194), not `dhammadiary://`.
- A universal link could open Dhamma Diary with the logs in the address (inferred). It needs a file hosted on a website. If the link opened in the browser instead, the logs could reach that site, which strains the no-server rule.
- An ordinary `dhammadiary://` link on an old-style settings page is [not blocked by Pebble's own link check](https://github.com/coredevices/mobileapp/blob/2.2.0.5/pebble/src/commonMain/kotlin/coredevices/pebble/ui/WatchappSettingsScreen.kt#L488). Whether iOS then opens Dhamma Diary is unknown.

## Route 5: Shortcuts, pins and notifications

- The Pebble app's Shortcuts actions can [send a notification](https://github.com/coredevices/mobileapp/blob/2.2.0.5/iosApp/iosApp/PebbleShortcuts.swift#L325), [add a timeline pin](https://github.com/coredevices/mobileapp/blob/2.2.0.5/iosApp/iosApp/PebbleShortcuts.swift#L525) or open a watch app. A pin could **show** the day's logs or the date on the watch. The watch app itself can't read it (inferred).
- No action returns data from a watch app. The Pebble Chat actions work only for [Pebble's own chat feature](https://github.com/coredevices/mobileapp/blob/2.2.0.5/iosApp/iosApp/PebbleShortcuts.swift#L640).
- One odd exception: [Get Watch Screenshot](https://github.com/coredevices/mobileapp/blob/2.2.0.5/iosApp/iosApp/PebbleShortcuts.swift#L776). The watch could draw its logs as a code and Dhamma Diary could read the picture. Possible in theory, too fragile to plan on.
- **Notification buttons:** Apple gives the watch at most one positive and one negative action per notification, and iOS decides [what they do](https://developer.apple.com/library/archive/documentation/CoreBluetooth/Reference/AppleNotificationCenterServiceSpecification/Specification/Specification.html). At best that is a white/black answer to a Dhamma Diary notification, with no free logging. It would also need a new kind of notification, which the project rules don't allow without asking.

## Route 6: Developer Connection

The Pebble app can run a [WebSocket server on port 9000](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/commonMain/kotlin/io/rebble/libpebblecommon/connection/devconnection/DevConnectionLANServer.kt#L77) that [relays raw watch messages](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/commonMain/kotlin/io/rebble/libpebblecommon/connection/devconnection/DevConnectionLANServer.kt#L110) both ways. Dhamma Diary could connect to it (inferred).

Don't build on it. The code shows no sign-in check, and it listens on [every network interface](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/commonMain/kotlin/io/rebble/libpebblecommon/connection/devconnection/DevConnectionLANServer.kt#L154). It is a developer setting [remembered only in memory](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/commonMain/kotlin/io/rebble/libpebblecommon/connection/devconnection/DevConnectionManager.kt#L29), so it does not come back after the Pebble app restarts. It could help with testing.

## Ruled out

**PebbleKit iOS.** The official page says it ["has been discontinued"](https://developer.repebble.com/guides/communication/using-pebblekit-ios/), points developers to Android and names no replacement. In the app, the iOS slot for companion apps [returns nothing](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/iosMain/kotlin/io/rebble/libpebblecommon/connection/endpointmanager/CompanionAppLifecycleManager.ios.kt#L17). PebbleKit 2 exists only in the Android code. Plugins are the nearest thing to a successor, though not described as one.

**Direct Bluetooth.**
- PebbleOS used to let another iPhone app host its own service and talk to its watch app. That was how PebbleKit iOS worked. It was [removed on 27 Nov 2026](https://github.com/coredevices/PebbleOS/commit/10ac82f3aed4589873c7463d9f219fda875d6e1b), and 4.48.3 [refuses such services](https://github.com/coredevices/PebbleOS/blob/v4.48.3/subsys/pp/transports/gatt/ppogatt.c#L863). A line in the [Bluetooth docs](https://github.com/coredevices/PebbleOS/blob/v4.48.3/docs/subsystems/bluetooth.md) still mentions other apps, but the code disagrees.
- Releases 4.27.9 and 4.30.6 lack that check, so it may still work there. It would break on update.
- iOS does let apps [share a connected device](https://developer.apple.com/documentation/corebluetooth/cbcentralmanager/retrieveconnectedperipherals(withservices:)). But posing as the Pebble app, or using the watch's own "reversed" service, would [displace the Pebble app's connection](https://github.com/coredevices/PebbleOS/blob/v4.48.3/subsys/pp/transports/gatt/ppogatt.c#L973).
- Watch apps can't advertise or serve Bluetooth data themselves. The only Bluetooth functions I found in the [list offered to them](https://github.com/coredevices/PebbleOS/blob/v4.48.3/tools/generate_native_sdk/exported_symbols.json) report whether the phone is connected.

**Data Logging.** The docs say JavaScript [can't receive it](https://developer.repebble.com/guides/communication/datalogging/). On iOS the phone app accepts the data and [passes it to an internal stream](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/commonMain/kotlin/io/rebble/libpebblecommon/datalogging/Datalogging.kt#L78) that only the Android code reads. Logs sent this way would probably vanish (inferred).

**Apple Health.** The Pebble app writes [its own steps, heart rate, sleep and similar records](https://github.com/coredevices/mobileapp/blob/2.2.0.5/pebble/src/commonMain/kotlin/coredevices/pebble/health/PlatformHealthSync.kt#L135). I found no way for a watch app to add custom data. Apple also forbids [false data in HealthKit](https://developer.apple.com/app-store/review/guidelines/).

**Calendar and Reminders.** Calendar events reach the watch for display, but on iOS their pins [carry no actions](https://github.com/coredevices/mobileapp/blob/2.2.0.5/libpebble3/src/iosMain/kotlin/io/rebble/libpebblecommon/calendar/IosCalendarActionHandler.kt#L11). A plugin can read calendar events (`calendar/event` in the [plugin guide](https://developer.repebble.com/guides/plugins/preview/)), so Dhamma Diary could pass the date through a calendar event. That would clutter the user's calendar and works one way. I found no route from a watch app to Apple Reminders.

## What to prove on a real iPhone and watch

In this order. The first three decide whether route 1 stands.

1. **Can the folder be picked?** Does Dhamma Diary's folder appear in the Pebble app's picker, and does a test plugin write a file Dhamma Diary can read?
2. **Does it work with the phone locked in a pocket,** with Dhamma Diary closed and the Pebble app in the background? By default files are available [after the first unlock](https://developer.apple.com/documentation/uikit/encrypting-your-app-s-files), but writing across apps needs checking.
3. **Does access last** after restarting the phone, and after updating each app?
4. **How long does it take** from opening the watch app to seeing the day's logs?
5. **Recovery:** Bluetooth off, phone away, Pebble app force-quit, phone restarted but not unlocked. Are queued logs delivered once each?
6. **Watch storage:** how many logs fit? Older apps get 4 KB; newer firmware [reports its limit](https://github.com/coredevices/PebbleOS/blob/v4.48.3/pebble/applib/persist.h#L53).
7. **Permission wording:** what does the user see at install and at the folder pick?
8. **Only if route 1 fails:** does JavaScript reach `localhost` while Dhamma Diary is on screen, with no network prompt? Does the app-open automation run silently?

A throwaway test needs little: the two file-sharing settings in a scratch iPhone app, plus a watch app with one button, one plugin action and a settings page with a folder button.
