---
key: ExtendedAircraftMissions
scope: aircrafttype
summary: "Turns on the extended flight behaviour of an airport-bound aircraft of this type."
when_omitted:
  kind: value
  value: "the [General] value"
---

`ExtendedAircraftMissions` is a Phobos key for an aircraft type. With `yes` the keys [`ExtendedAircraftMissions.SmoothMoving`](/keys/extendedaircraftmissions.smoothmoving/#scope-aircrafttype), [`ExtendedAircraftMissions.EarlyDescend`](/keys/extendedaircraftmissions.earlydescend/#scope-aircrafttype) and [`ExtendedAircraftMissions.RearApproach`](/keys/extendedaircraftmissions.rearapproach/#scope-aircrafttype) default to `yes`. An aircraft that is not in a team and is not a loaner also changes its missions: a guarding aircraft that has an area to guard and ammunition goes back to the area guard; an area guard hovers over its area looking for targets, circling at its turning radius, and goes back to a dock when it has no ammunition; an aircraft that had a dock when its area guard picked a target goes back to guarding that area after the attack if it has ammunition left; and an airport-bound aircraft keeps looking for a dock, drops its target and flies back to its guard area when it has strayed more than 1.1 times its range from it, and, with no dock in the air, crashes unless [`ExtendedAircraftMissions.UnlandDamage`](/keys/extendedaircraftmissions.unlanddamage/#scope-aircrafttype) says otherwise. The player can also order such an aircraft to guard an object with the guard-area keys; without the key, that order over an object moves the aircraft there.

```ini title="rulesmd.ini"
[HARRIER] ; example AircraftType
ExtendedAircraftMissions=yes
```
