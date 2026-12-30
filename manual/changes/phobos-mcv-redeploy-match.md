---
title: Keep a map's MCV redeploy switch out of the match options
category: fix
release: 0.2.0
targets:
- type: system
  id: phobos-scripting
  effect: changed
credit: [MentalHomiega]
---

Trigger action 510 (Toggle MCV Redeploy) changes the running match alone. Before, it changed the match options as well, so the next room or skirmish began with the map's setting.
