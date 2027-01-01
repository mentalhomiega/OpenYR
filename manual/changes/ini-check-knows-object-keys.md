---
title: Recognize more Phobos and Ares keys in the INI check
category: fix
release: 0.2.0
targets:
- type: system
  id: phobos-general-keys
  effect: changed
credit: [MentalHomiega]
---

The INI check reported about 240 keys that infantry, vehicles, aircraft and structures share as keys the engine does not read. It now recognizes them. Three Phobos keys that change nothing in OpenYR are no longer reported either.
