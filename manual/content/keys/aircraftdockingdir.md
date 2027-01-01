---
key: AircraftDockingDir
summary: "The direction in which an aircraft stands on this structure, from 0 to 255."
see_also: [AircraftDockingDir.DefaultToPoseDir, NumberOfDocks]
when_omitted:
  kind: value
  value: "the direction of the structure"
---

`AircraftDockingDir` is a Phobos key. 0 is north, 64 is east, 128 is south and 192 is west. `AircraftDockingDir0`, `AircraftDockingDir1` and so on set each dock of [`NumberOfDocks`](/keys/numberofdocks/), and a dock without its own value takes that of dock 0.

```ini title="rulesmd.ini"
[GAAIRC]
AircraftDockingDir=64
```
