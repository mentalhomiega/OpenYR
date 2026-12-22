---
title: "Let soldiers into a badly damaged bunker in Ares rules"
category: fix
release: 0.2.0
targets:
- type: system
  id: garrisons
  effect: changed
- type: key
  id: CanBeOccupied
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, soldiers can enter a structure at red health that a player can build, such as the Battle Bunker, as in Ares. Only structures with `TechLevel=-1`, which put their occupants out at red health, still refuse them then.
