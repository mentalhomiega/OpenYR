---
title: Add the commands of Phobos for mod makers
category: feature
release: 0.2.0
targets:
- type: system
  id: phobos-general-keys
  effect: changed
credit: [MentalHomiega]
---

Ten commands can be given a key: `Display Damage Numbers` shows each hit and repair as a number, `Dump ObjectInfo` shows and logs what an object is doing, `Save Variables to File` writes the map variables to `locals.ini` and `globals.ini`, and `FrameByFrame` with `Step1Frames` to `Step60Frames` runs the game some frames at a time. They follow [`DebugKeysEnabled`](/keys/debugkeysenabled/) and, but for the variables, work in a game without other players.
