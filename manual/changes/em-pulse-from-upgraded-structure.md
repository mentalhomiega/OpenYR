---
title: Fire an EM pulse from the structure whose upgrade grants it
category: fix
release: 0.2.0
targets:
- type: key
  id: EMPulse.Cannons
  scope: superweapontype
  effect: changed
credit:
- MentalHomiega
---

An EM pulse super weapon with no [`EMPulse.Cannons`](/keys/empulse.cannons/) that an upgrade grants fires from the structures that take the upgrade. It used to fire from any `EMPulseCannon=yes` structure of the house.
