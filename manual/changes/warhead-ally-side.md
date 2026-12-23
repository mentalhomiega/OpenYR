---
title: Judge the friends and enemies of a warhead from the attacker's side
category: fix
release: 0.2.0
targets:
- type: key
  id: AffectsAllies
  effect: changed
- type: key
  id: AffectsEnemies
  effect: changed
credit:
- MentalHomiega
---

`AffectsAllies=no` and `AffectsEnemies=no` ask whether the attacker's house counts the object's owner as an ally, as the original does. The test used to ask the object's owner instead, which gave the opposite answer where only one of the two houses is allied with the other. In the Mental Omega mission Blood Rage, the tower that strengthens Libra also gave the player's army thirty times its firepower.
