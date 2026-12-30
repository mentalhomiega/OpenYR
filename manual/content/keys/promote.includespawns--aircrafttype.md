---
key: Promote.IncludeSpawns
scope: aircrafttype
summary: "With yes, the aircraft this object spawns are raised to its rank."
see_also: [Spawns, Promote.IncludePassengers, "system:veterancy"]
when_omitted:
  kind: value
  value: "the [General] value"
---

`Promote.IncludeSpawns` is a Phobos key for an object with [`Spawns`](/keys/spawns/). With `yes`, every aircraft it spawned that is alive takes its rank when their own is lower, both when the object is promoted and when a lost aircraft is replaced. An aircraft never loses a rank this way.

When the type leaves the key out, the [`[General]` value](/keys/promote.includespawns/#scope-global-rules) applies.

```ini title="rulesmd.ini"
[MYCARRIER] ; example VehicleType
Spawns=HORNET
SpawnsNumber=3
Promote.IncludeSpawns=yes
```
