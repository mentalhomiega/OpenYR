---
title: Give single burst shots their own firing offset (FLH.Burst)
category: feature
release: 0.2.0
targets:
- type: system
  id: firing-geometry
  effect: changed
credit: [MentalHomiega]
---

An art section's `PrimaryFireFLH.Burst<n>`, `SecondaryFireFLH.Burst<n>` and `Weapon<n>FLH.Burst<n>` keys, and their `Elite` forms, now place single shots of a burst, as Phobos does. Types without the keys fire from the same points as before.
