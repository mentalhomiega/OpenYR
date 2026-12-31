---
key: Crashable
scope: aircrafttype
label: Falls when destroyed
see_also: [CrashingSound, "system:emp-pulse", "system:destruction-and-debris"]
when_omitted:
  kind: value
  value: "yes"
---

In Ares rules, which declare [armor types](/systems/armor-types/), an aircraft with `Crashable=no` that is destroyed in the air does not fall. It is destroyed where it flies, as an aircraft on the ground is, and does not play its [`CrashingSound`](/keys/crashingsound/). Its passengers die with it. In other rules the key does nothing here, and every aircraft destroyed in the air falls. An aircraft that crashes with strength left, as one with nowhere to land or one in an ion storm does, falls whatever the key says.

An [EMP pulse](/systems/emp-pulse/#aircraft) that catches the aircraft destroys it with damage equal to its full strength from [`C4Warhead`](/keys/c4warhead/), unless its type is immune. A type with `Crashable=yes` crashes instead, or is only stunned when it stands on the ground.

```ini title="rulesmd.ini"
[ORCA] ; example AircraftType that is destroyed in place
Crashable=no
```
