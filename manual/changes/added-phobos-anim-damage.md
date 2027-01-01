---
title: Add the Phobos keys for the damage of animations
category: feature
release: 0.2.0
targets:
- type: system
  id: animation-settings
  effect: changed
- type: key
  id: AnimDamage.DealtByInvoker
  effect: added
- type: key
  id: AnimDamage.ApplyFirepowerMult
  effect: added
- type: key
  id: Damage.DealtByInvoker
  effect: added
- type: key
  id: Damage.ApplyFirepowerMult
  effect: added
- type: key
  id: Damage.ApplyOncePerLoop
  effect: added
credit: [MentalHomiega]
---

The damage of an animation can come from the object that made it, with its firepower, and can be dealt once in each loop. [Animations of Phobos mods](/systems/animation-settings/#damage) describes the keys.
