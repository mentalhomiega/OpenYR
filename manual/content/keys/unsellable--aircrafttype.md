---
key: Unsellable
scope: aircrafttype
label: Aircraft sale at a dock
see_also: [UnitSell, UnitsUnsellable]
when_omitted:
  kind: inherited
  note: "[General] UnitsUnsellable."
---

With `Unsellable=yes`, a aircraft of this type cannot be sold at a [`UnitSell=yes`](/keys/unitsell/#scope-buildingtype) structure: the sell tool shows no sell cursor over it while it stands on the pad. With `no` it can be sold there even when [`UnitsUnsellable=yes`](/keys/unitsunsellable/). An Ares key on vehicle and aircraft types.
