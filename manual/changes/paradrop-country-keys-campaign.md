---
title: Use a country's paradrop keys for a campaign house named otherwise
category: fix
release: 0.2.0
targets:
- type: key
  id: ParaDrop.Types
  scope: superweapontype
  effect: changed
- type: key
  id: ParaDrop.Num
  scope: superweapontype
  effect: changed
- type: key
  id: ParaDrop.Aircraft
  scope: superweapontype
  effect: changed
credit: [MentalHomiega]
---

`ParaDrop.<country>.Types`, `.Num` and `.Aircraft` now apply to a campaign house by its `Country`, whatever the house is called. They were looked up by the house's own name, so in Mental Omega's Death's Hand the "Latin House" dropped GIs and Hijackers in place of the map's Shock Troopers and Eradicators.
