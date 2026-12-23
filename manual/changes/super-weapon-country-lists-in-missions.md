---
title: Match the country lists of a superweapon in campaign missions
category: fix
release: 0.2.0
targets:
- type: key
  id: SW.RequiredHouses
  scope: superweapontype
  effect: changed
- type: key
  id: SW.ForbiddenHouses
  scope: superweapontype
  effect: changed
- type: key
  id: SuperWeaponSidebar.RequiredHouses
  effect: changed
- type: key
  id: SuperWeaponSidebar.PriorityHouses
  effect: changed
credit:
- MentalHomiega
---

[`SW.RequiredHouses`](/keys/sw.requiredhouses/), [`SW.ForbiddenHouses`](/keys/sw.forbiddenhouses/) and the superweapon sidebar's country lists now test the country that a mission's house names with `Country=`. They tested the house itself before, so a mission house named differently from its country, such as "UnitedStates House", was in no list: a weapon with required countries never came, and a forbidden one was not held back. The Time Freeze in the Mental Omega mission Hamartia is one such weapon.
