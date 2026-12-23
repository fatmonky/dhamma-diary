# PROTOTYPE: the stone and the slide on a Pebble Time 2

Throwaway. Never merge. Question: how do the stone and the noisy/still slide look and feel on the wrist?
Ticket: https://trello.com/c/g2YTsFNe

Three looks for a noisy mind (Grain, Rings, Rough stone), with the buzz, button scheme and greys switched
separately. Press Back for the menu. Nothing is saved.

    pebble build && pebble install --emulator emery

- Touch: swipe sideways flips; hold 0.8 s logs; hold a moment then slide up/down, let go to note.
- Buttons, "Hold and let go": Select flips (hold logs); hold Up/Down to slide, let go to note; press Down to undo, for 10 s after logging.
- Buttons, "Step, then Select": Up/Down moves one step, Select notes, Back cancels.
- `-DAUTOTEST` (or `#define AUTOTEST 1` at the top of main.c) plays touches through the real handler.
