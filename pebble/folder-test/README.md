# Folder test (throwaway)

Does a log get from a Pebble Time 2 to a file an iPhone app can read, and a message back, with no server? For the Trello ticket https://trello.com/c/yjhXi10W. Never merge this. It doesn't touch Dhamma Diary or its data.

- `phone/`: scratch iPhone app that shares its Documents folder. `xcodegen generate`, then build. Raise `CURRENT_PROJECT_VERSION` in `project.yml` for the update test.
- `watch/`: watch app and plugin. `pebble build` makes `build/watch.pbw`. `node --test plugin.test.cjs` tests the plugin.

On the watch, Select logs and Up reads the phone's message. "Waiting" counts logs the phone hasn't confirmed as saved. A log leaves the watch only after its file has been written and read back.
