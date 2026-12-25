---
title: Keep a player's stunned unit in its team
category: fix
release: 0.2.0
targets:
- type: system
  id: emp-pulse
  effect: changed
credit: [MentalHomiega]
---

With Ares rules, a unit of a human player that a trigger has put in a team stays in the team when an EMP warhead stuns it, and goes on with the team's script when the stun ends. Before, it left the team, and the Mental Omega mission Hamartia could not go on after the Dybbuk Hive was destroyed, because Tanya never walked to the train. A computer player's unit still leaves its team.
