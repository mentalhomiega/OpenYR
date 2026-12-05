---
title: Add Ares Rubble.Destroyed
category: feature
release: 0.2.0
targets:
- type: key
  id: Rubble.Destroyed
  effect: added
- type: key
  id: Rubble.Destroyed.Owner
  effect: added
- type: key
  id: Rubble.Destroyed.Strength
  effect: added
- type: key
  id: Rubble.Destroyed.Remove
  effect: added
- type: key
  id: Rubble.Destroyed.Anim
  effect: added
credit: [MentalHomiega]
---

A structure with `Rubble.Destroyed` turns into the named structure type when it is destroyed, with its owner and starting strength set by `Rubble.Destroyed.Owner` and `Rubble.Destroyed.Strength`. `Rubble.Destroyed.Remove` and `Rubble.Destroyed.Anim` are read too. Structures that set none of these keys are unchanged.
