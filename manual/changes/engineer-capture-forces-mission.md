---
title: Switch a computer soldier to the Capture mission at once
category: fix
release: 0.2.0
targets:
- type: system
  id: capture
  effect: changed
credit:
- MentalHomiega
---

A computer player's soldier that takes a structure as its target by capturing it, such as an `Engineer=yes` soldier, one that infiltrates or one that garrisons it, now takes up the Capture mission on the spot, as gamemd's attack and hunt missions for soldiers do. It used to wait for the next mission change, which restarted its walk to the structure each time a team script retargeted it. A drop-pod engineer of a team on an Attack Waypoint line, such as the one in Mental Omega's Epsilon 04, wandered about the landing zone until a Humvee shot it, so the player never received a base.

A team whose member is on the Sabotage mission is also left alone by the Attack line, as the Capture mission already was.
