---
key: CombatAlert
scope: aircrafttype
summary: "Turns combat alerts off or on for one object type."
when_omitted:
  kind: value
  value: "the CombatAlert.Default value, else yes unless the type is Insignificant or Spawned"
---

`CombatAlert` is a Phobos key. With `no`, hits on objects of this type never raise a combat alert; with `yes` they can even when the type is `Insignificant=yes` or `Spawned=yes`. It has no effect unless [`[AudioVisual]` `CombatAlert`](/keys/combatalert/#scope-global-rules) is `yes`.

```ini title="rulesmd.ini"
[MyDrone] ; example VehicleType
CombatAlert=no
```
