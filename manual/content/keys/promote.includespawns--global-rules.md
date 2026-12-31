---
key: Promote.IncludeSpawns
scope: global-rules
summary: "Whether spawned aircraft are raised to their spawner's rank, for types that do not say."
see_also: [Spawns]
when_omitted:
  kind: value
  value: "no"
---

This Phobos key is the value [`Promote.IncludeSpawns`](/keys/promote.includespawns/#scope-aircrafttype) takes on a type that does not set it.

```ini title="rulesmd.ini"
[General]
Promote.IncludeSpawns=yes
```
