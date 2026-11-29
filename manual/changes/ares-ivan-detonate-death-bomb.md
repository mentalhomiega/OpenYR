---
title: Let death bombs be set off by hand with CanDetonateDeathBomb
category: feature
release: 0.2.0
targets:
- type: key
  id: CanDetonateDeathBomb
  effect: added
- type: key
  id: IvanBomb.CanDetonateDeathBomb
  effect: added
- type: system
  id: ivan-bombs
  effect: changed
credit: [MentalHomiega]
---

Death bombs follow `CanDetonateDeathBomb` and the weapon's `IvanBomb.CanDetonateDeathBomb` when the player clicks to set them off.
