---
title: Lift delivered flyers off the ground
category: fix
release: 0.2.0
targets:
- type: key
  id: Deliver.Types
  scope: superweapontype
  effect: changed
- type: system
  id: superweapons
  effect: changed
credit:
- MentalHomiega
---

A unit that never lands and that a `Type=UnitDelivery` weapon brings in now takes off from where it was put down, as in Ares. The bubble of Mental Omega's Kingsnakes and the pteranodons of its Decoy Squadron stayed on the ground.

A type with a [`JumpjetHeight`](/keys/jumpjetheight/) under 208 leptons, which would hover just above the ground, stays where it was put. That is the field of Mental Omega's Magnetic Beam, which holds vehicles only while it stands in its cell.
