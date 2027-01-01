---
key: Ammo
scope: warheadtype
summary: "The rounds the targets gain, or lose with a number below 0."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "0"
---

`Ammo` is a Phobos key. Only objects with a limited `Ammo` are changed, and their ammunition stays between 0 and that limit.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
Ammo=-2
```
