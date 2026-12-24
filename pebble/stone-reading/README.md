# PROTOTYPE: Stone Face with its two reading screens (throwaway)

Question (Trello "today's view and tonight's passage on the watch"): what do the reading screens show, and how do you reach them?

Build with `./build.sh`, giving `build/stone-face.pbw`. It has the same app ID as Stone Face, so it replaces it on the watch.

- Tap Up, or swipe down quickly: Today. Tap Down, or swipe up quickly: tonight's passage. Holding still slides the stone.
- On either screen: Select = next look, hold Select = next sample. Back, the opposite direction or a sideways swipe returns.
- Today returns to the face after 20 s, the passage after 90 s.
- Logs made on the watch are real and kept there. The "phone's" logs and the eight passages are samples.

All 156 passages fit on one page: 4 at size 28, 75 at 24 and 77 at 18.
