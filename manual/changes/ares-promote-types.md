---
title: Add Ares type changes on promotion
category: feature
release: 0.2.0
targets:
- type: key
  id: Promote.VeteranType
  effect: added
- type: key
  id: Promote.EliteType
  effect: added
- type: key
  id: Promote.VeteranType
  scope: infantrytype
  effect: added
- type: key
  id: Promote.VeteranType
  scope: unittype
  effect: added
- type: key
  id: Promote.VeteranType
  scope: aircrafttype
  effect: added
- type: key
  id: Promote.EliteType
  scope: infantrytype
  effect: added
- type: key
  id: Promote.EliteType
  scope: unittype
  effect: added
- type: key
  id: Promote.EliteType
  scope: aircrafttype
  effect: added
- type: key
  id: Promote.VeteranExperience
  effect: added
- type: key
  id: Promote.EliteExperience
  effect: added
credit: [MentalHomiega]
---

Infantry, vehicles and aircraft can become another type of their kind when promoted to veteran or elite, with `Promote.VeteranType` and `Promote.EliteType`, and gain or lose experience after the change with `Promote.VeteranExperience` and `Promote.EliteExperience`. A change is also refused when the new type would gain a mind control, temporal or parasite weapon the object was made without, or when an infantryman or vehicle in a transport would no longer be accepted by it, and the owner's prerequisites are checked again after a change.
