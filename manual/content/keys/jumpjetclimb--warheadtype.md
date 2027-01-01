---
key: JumpjetClimb
scope: warheadtype
summary: "The `JumpjetClimb` of vehicles that the warhead lifts."
see_also: [IsLocomotor, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value of the vehicle"
---

`JumpjetClimb` is a Phobos key. It belongs on a warhead with `IsLocomotor=yes`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
JumpjetClimb=5
```
