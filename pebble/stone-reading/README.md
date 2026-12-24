# PROTOTYPE: Stone Face with its two reading screens (throwaway)

Question (Trello "today's view and tonight's passage on the watch"): what do the reading screens show, and how do you reach them?

Build with `./build.sh`, giving `build/stone-face.pbw`. It has the same app ID as Stone Face, so it replaces it on the watch.

- Tap Up, or swipe down quickly: Today. Tap Down, or swipe up quickly: tonight's passage. Holding still slides the stone.
- On either screen: hold Select = next sample. Back, the opposite direction or a sideways swipe returns.
- Today returns to the face after 20 s, the passage after 90 s.
- Logs made on the watch are real and kept there. The "phone's" logs and the eight passages are samples.

PJ's choices (24 Dec 2026): the chart for Today; for the passage, the excerpt the phone's passage widget shows, then its question, both at size 28, scrolled.
The first version, with three looks for each screen, is in commit f3b950b.

Back on the stone closes the app and the firmware decides what shows next: the app list if Stone Face was opened from there, else the watchface.
For testing, Select on Today opens the touch guard, battery and last logs.
