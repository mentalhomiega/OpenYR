---
title: Paradrop weapons can drop vehicles
category: fix
release: 0.2.0
targets:
- type: system
  id: superweapons
  effect: changed
- type: key
  id: ParaDrop.Types
  scope: superweapontype
  effect: changed
credit: [MentalHomiega]
---

A `ParaDrop.Types=` list can name vehicles as well as infantry. Vehicles used to be skipped, so Mental Omega's Tank Drop, Bloodhounds, Terror Drop, Repair Drone and reinforcement pad sent no plane.
