---
title: Show the missions of several mission packs at once in the mission list
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

The mission list has a *Campaign* and a *Custom* side. *Campaign* lists the missions of the game. *Custom* lists the missions of every mission pack of the running game (`Type=missions`) under headings that carry the pack's name. Each pack's battle file, mission list and grouping are read from its own folder, so two packs that use the same map file name each start their own map, and the record of won missions keeps their stars apart. See [Mission packs](/formats/mod-ini/#mission-packs).
