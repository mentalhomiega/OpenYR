---
title: "Announce what a temporal weapon attacks and erases"
category: fix
release: 0.2.0
targets:
- type: system
  id: temporal-weapons
  effect: changed
- type: system
  id: base-attacked
  effect: changed
credit:
- MentalHomiega
---

A structure that a temporal weapon starts to warp now counts as attacked: its owner hears that the base is under attack and gets the radar event, and the house's attacked triggers spring. An object that is erased is announced as lost, as in Yuri's Revenge. Before, only a warped harvester gave a warning.
