---
key: ExtendedAircraftMissions.UnlandDamage
scope: aircrafttype
summary: "The damage an airport-bound aircraft takes every four frames while it is in the air with no dock to land at."
when_omitted:
  kind: value
  value: "the [General] value"
---

`ExtendedAircraftMissions.UnlandDamage` applies to an aircraft type with `AirportBound=yes` that is not a loaner. A value of 0 or more stops the aircraft from crashing at once when it has no dock: it goes into an area guard of a clear place and circles there, taking this much damage every four frames, which a value of 0 turns off. A negative value keeps the usual crash when it goes idle without a dock, and with [`ExtendedAircraftMissions`](/keys/extendedaircraftmissions/#scope-aircrafttype) on, crashes it whenever it is in the air with no dock.

```ini title="rulesmd.ini"
[HARRIER] ; example AircraftType
ExtendedAircraftMissions.UnlandDamage=10
```
