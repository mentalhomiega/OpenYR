---
title: Credit the damage of an attached effect's animation to the attacker
category: fix
release: 0.2.0
targets:
- type: key
  id: AttachEffect.Animation
  scope: warheadtype
  effect: changed
credit:
- MentalHomiega
---

The animation that a warhead's [`AttachEffect.Animation`](/keys/attacheffect.animation/#scope-warheadtype) shows now belongs to the house whose hit attached it, so its damage spares or reaches the allies of that house. It belonged to the house of the object that was hit before, which in the Mental Omega mission Hamartia killed Libra early and stopped the mission.
