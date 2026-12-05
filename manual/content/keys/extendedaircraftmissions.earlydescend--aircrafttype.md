---
key: ExtendedAircraftMissions.EarlyDescend
scope: aircrafttype
summary: "An aircraft heading for its dock starts to descend before it is over the dock."
when_omitted:
  kind: value
  value: "the value of ExtendedAircraftMissions"
---

`ExtendedAircraftMissions.EarlyDescend` applies to an aircraft flying to the structure it docks at, or to the carrier that launched it. Within the aircraft's `SlowdownDistance` of that place its flight level falls in proportion to the distance left, so it reaches the ground as it arrives. Without the key it flies level until it is over the dock and then drops. With [`ExtendedAircraftMissions.RearApproach`](/keys/extendedaircraftmissions.rearapproach/#scope-aircrafttype) on as well, the descent starts only when the aircraft is facing within a quarter turn of its landing direction.

```ini title="rulesmd.ini"
[HARRIER] ; example AircraftType
ExtendedAircraftMissions.EarlyDescend=yes
```
