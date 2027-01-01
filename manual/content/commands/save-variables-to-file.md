---
command_id: Save Variables to File
---

Writes the local variables of the map to `locals.ini` and the global ones to `globals.ini` in the user folder. They go in a section named after the map file, and the other sections of the files stay. [`SaveVariablesOnScenarioEnd`](/systems/phobos-general-keys/#for-mod-makers) does the same when a game ends. It has no default key. With [`DebugKeysEnabled=no`](/keys/debugkeysenabled/) it shows a message instead.
