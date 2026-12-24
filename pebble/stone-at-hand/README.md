# PROTOTYPE: having the stone at hand on a Pebble Time 2

Throwaway. Never merge. Question: how is the stone at hand while the watch still tells the time?
Ticket: https://trello.com/c/1J1ZwEWF

`./build.sh` makes two apps from one source, in `build/`:

- **Stone Face**: shows the time and stays open in place of a watchface. Touch is off until a button is pressed,
  and off again 10 s after the last use (arrows show when it's on). Buttons always work. Back opens a menu:
  touch guard, battery since opening, leave, and the last five logs.
- **Stone Button**: opened from any watchface with Settings > Quick Launch. Goes back when the 10 s Undo ends, on Back,
  or after 20 s unused.

The stone and slide are the ones approved in `../stone-prototype`. Counts are kept on the watch, per app, for the day.
`EXTRA="#define AUTOTEST 1" ./build.sh` builds copies that play touches and presses through the real handlers.
