---
title: Add Ares Unsellable for vehicles and aircraft and UnitsUnsellable
category: feature
release: 0.2.0
targets:
- type: key
  id: UnitsUnsellable
  effect: added
- type: key
  id: Unsellable
  scope: unittype
  effect: added
- type: key
  id: Unsellable
  scope: aircrafttype
  effect: added
credit: [MentalHomiega]
---

Vehicle and aircraft types can refuse to be sold at UnitSell docks with `Unsellable=yes`, and `[General] UnitsUnsellable` sets the default.
