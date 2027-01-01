---
key: JumpjetDeviation
scope: warheadtype
summary: "The `JumpjetDeviation` of vehicles that the warhead lifts."
see_also: [IsLocomotor, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value of the vehicle"
---

`JumpjetDeviation` is a Phobos key. It belongs on a warhead with `IsLocomotor=yes`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
JumpjetDeviation=40
```
