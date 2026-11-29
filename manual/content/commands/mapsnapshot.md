---
command_id: MapSnapshot
---

Saves the game as it stands as a map file in the user folder, named `snapshot_0000.map`, `snapshot_0001.map` and so on, taking the first number not yet used, and says which name it used. The file is written as a single-player map: the map and its terrain, overlays and smudges, every house, every unit, soldier, aircraft and structure on the map with its owner, health and facing, and the scenario's triggers, tags, teams, task forces, scripts and AI triggers. Objects inside transports or buildings are not written. The map can be opened in a map editor. It has no default key, and nothing in the game changes when it runs. With [`DebugKeysEnabled=no`](/keys/debugkeysenabled/) it writes nothing and shows a message instead.
