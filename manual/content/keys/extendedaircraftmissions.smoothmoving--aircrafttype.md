---
key: ExtendedAircraftMissions.SmoothMoving
scope: aircrafttype
summary: "An airport-bound aircraft on a move order heads for its dock once it is near its destination."
when_omitted:
  kind: value
  value: "the value of ExtendedAircraftMissions"
---

`ExtendedAircraftMissions.SmoothMoving` applies to an aircraft type with `AirportBound=yes` that is not in a team and is not a loaner. When such an aircraft comes within half its `SlowdownDistance`, or within its turning radius if that is more, of the destination of its move order, it ends the order and goes idle, which sends it back to its dock, instead of flying on until it has stopped.

```ini title="rulesmd.ini"
[HARRIER] ; example AircraftType
ExtendedAircraftMissions.SmoothMoving=yes
```
