---
key: JumpjetHeight
scope: warheadtype
summary: "The `JumpjetHeight` of vehicles that the warhead lifts."
see_also: [IsLocomotor, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value of the vehicle"
---

`JumpjetHeight` is a Phobos key. It belongs on a warhead with `IsLocomotor=yes`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
JumpjetHeight=500
```
