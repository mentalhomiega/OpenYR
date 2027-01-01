---
key: AircraftDockingDir.DefaultToPoseDir
scope: global-rules
summary: "Whether an aircraft on a dock without AircraftDockingDir faces `PoseDir`."
see_also: [AircraftDockingDir, PoseDir]
when_omitted:
  kind: value
  value: "no, it faces the way its dock does"
---

`AircraftDockingDir.DefaultToPoseDir` is a Phobos key. The art section of a structure can set its own value.

```ini title="rulesmd.ini"
[AudioVisual]
AircraftDockingDir.DefaultToPoseDir=yes
```
