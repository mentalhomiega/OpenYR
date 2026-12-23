---
title: Give the animation of an attached effect to the attacker
category: fix
release: 0.2.0
targets:
- type: key
  id: AttachEffect.Animation
  scope: warheadtype
  effect: changed
credit: [MentalHomiega]
---

The animation of an effect that a warhead attaches now belongs to the house that fired the warhead. Before, it belonged to the victim's house, so an animation with a warhead for allies only acted on the wrong side: the Stalker's draining grenade of Mental Omega healed its victim.
