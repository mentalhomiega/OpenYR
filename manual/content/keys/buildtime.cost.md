---
key: BuildTime.Cost
summary: The credits this type's build time is worked out from, in place of its Cost.
see_also: [Cost, BuildTime.Speed, "system:production"]
when_omitted:
  kind: inherited
  note: "The type's Cost."
---

`BuildTime.Cost` replaces the type's [`Cost`](/keys/cost/#scope-aircrafttype) in its base build time and changes nothing else: the price the house pays still comes from `Cost`. A value below `0` is the same as leaving the key out. A value of `0` gives a base time of 0, which [production steps](/systems/production/#production-steps) raise to the shortest build.

```ini title="rulesmd.ini"
[MTNK] ; example VehicleType
BuildTime.Cost=2000 ; builds as slowly as a 2000-credit vehicle, still costs its Cost
```
