---
key: AutoDeath.AfterDelay
scope: aircrafttype
summary: "Frames after its first check that an object dies."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "0 (no limit)"
---

`AutoDeath.AfterDelay` is a Phobos key. A value above `0` starts a count the first time the object is checked, which is its first frame on the map, and the object dies this many frames later. `0` and below set no limit.
