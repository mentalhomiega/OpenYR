---
title: List the Red Alert 2 missions without a mod
category: feature
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

New Campaign lists the 26 Red Alert 2 missions on a plain Yuri's Revenge installation: Boot Camp, the Allied and the Soviet missions, each under a heading of its own. Before, they showed only when a mod or the CnCNet client brought a campaign list that named them. The list is `ui/ra2campaigns.ini`. The names, briefings and pictures come from the player's own Red Alert 2 files, and a mission whose map those files lack is left out.

The list shows a Red Alert 2 mission's own picture. Before, the first missions of each side showed the Yuri's Revenge picture of the same name.

A saved game of a Red Alert 2 mission now takes the mission's name.

The missions are not listed again when another campaign list already names a Red Alert 2 mission. A total conversion does not get them; `[Missions] RedAlert2=` in its `mod.ini` decides otherwise.
