---
key: ExtendedAircraftMissions
scope: global-rules
summary: "Whether aircraft types use the extended flight behaviour, for types that do not say."
when_omitted:
  kind: value
  value: "no"
---

This Phobos key is the value [`ExtendedAircraftMissions`](/keys/extendedaircraftmissions/#scope-aircrafttype) takes on an aircraft type that does not set it.

```ini title="rulesmd.ini"
[General]
ExtendedAircraftMissions=yes
```
