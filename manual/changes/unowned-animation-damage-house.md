---
title: Give the damage of an unowned animation the house of what it sits on
category: fix
release: 0.2.0
targets:
- type: key
  id: Weapon
  scope: animtype
  effect: changed
- type: key
  id: Warhead
  scope: animtype
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, the damage of an animation with no owner counts as coming from the owner of the object it is attached to, or of the structure it belongs to, so `AffectsAllies=no`, `AffectsOwner=no` and `AffectsEnemies=no` hold for it. The ring that a warhead's `AttachEffect.Animation` puts on an object no longer hurts that object and its allies under an `AffectsAllies=no` warhead.
