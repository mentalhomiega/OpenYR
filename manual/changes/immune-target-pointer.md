---
title: Refuse attacks on immune objects
category: fix
release: 0.2.0
targets:
- type: key
  id: Immune
  effect: changed
- type: system
  id: target-selection
  effect: changed
credit:
- MentalHomiega
---

Over an object whose type is `Immune=yes`, such as a bridge repair hut, units and structures now show the refused pointer instead of the attack pointer, with or without the force-fire key, as in Yuri's Revenge. They used to take the order and fire without effect.
