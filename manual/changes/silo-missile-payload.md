---
title: Silo missiles drop their own payload on the target
category: fix
release: 0.2.0
targets:
- type: system
  id: superweapons
  effect: changed
- type: key
  id: Nuke.Payload
  scope: superweapontype
  effect: changed
credit: [MentalHomiega]
---

A silo weapon with `Nuke.Payload=` launches its `WeaponType=` missile, which drops the payload on the target. The payload used to go up from the silo and explode above it, so Mental Omega's Missile Strike and Boid Blitz did no damage at the target.
