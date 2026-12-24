---
title: Name skirmish saves after the map
category: fix
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

A skirmish's quick save was listed as `Quick Save: <none>` and its autosaves as `Auto-Save 1: <none>`, because a skirmish map gives no scenario name. We now use the name of the map, also as the name the Save dialog suggests. Saves made earlier keep their names.
