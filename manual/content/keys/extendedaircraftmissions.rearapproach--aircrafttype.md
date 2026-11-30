---
key: ExtendedAircraftMissions.RearApproach
scope: aircrafttype
summary: "An aircraft lands from behind its landing spot, flying in its landing direction."
when_omitted:
  kind: value
  value: "the value of ExtendedAircraftMissions"
---

`ExtendedAircraftMissions.RearApproach` applies to an aircraft flying to the structure it docks at, or to the carrier that launched it. The aircraft steers for a point behind the landing spot, opposite its landing direction, so that it arrives flying in that direction. An aircraft that is behind the spot flies straight in; one that is beside or ahead of it swings out to the side of the point behind the spot, by about its turning radius or its `SlowdownDistance`, whichever is more.

```ini title="rulesmd.ini"
[HARRIER] ; example AircraftType
ExtendedAircraftMissions.RearApproach=yes
```
