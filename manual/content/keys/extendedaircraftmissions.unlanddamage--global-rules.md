---
key: ExtendedAircraftMissions.UnlandDamage
scope: global-rules
summary: "The damage an aircraft takes every four frames with no dock to land at, for types that do not say."
when_omitted:
  kind: value
  value: "-1"
---

This Phobos key is the value [`ExtendedAircraftMissions.UnlandDamage`](/keys/extendedaircraftmissions.unlanddamage/#scope-aircrafttype) takes on an aircraft type that does not set it.

```ini title="rulesmd.ini"
[General]
ExtendedAircraftMissions.UnlandDamage=10
```
