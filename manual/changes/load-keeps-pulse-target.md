---
title: Keep the target of a cannon superweapon across a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
- type: system
  id: superweapons
  effect: changed
credit: [MentalHomiega]
---

A building that fires a superweapon as a cannon, by an `EMPulse=yes` type or Phobos's `EMPulse.SuperWeapons`, keeps its target in a saved game. Before, a building that had not fired yet when the game was saved fired at the place of the latest such superweapon, which differs when two of them were launched together.
