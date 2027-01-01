---
key: CreateAnimsOnZeroDamage
scope: warheadtype
summary: "Whether the animation of the warhead also plays for a damage of 0."
see_also: [AnimList, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[General]`"
---

`CreateAnimsOnZeroDamage` is a Phobos key.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
CreateAnimsOnZeroDamage=yes
```
