---
title: Let a generic warhead super weapon spare its own house
category: fix
release: 0.2.0
targets:
- type: system
  id: superweapons
  effect: changed
credit:
- MentalHomiega
---

The blast of a `Type=GenericWarhead` super weapon counts as an attack of the house that fires it, so its warhead's `AffectsAllies=no` and `AffectsOwner=no` spare that house and its allies.
