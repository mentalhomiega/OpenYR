---
key: AllowDamageOnSelf
scope: warheadtype
summary: "Whether the area damage of the warhead also hurts the object that fired it."
see_also: [DamageSelf, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[General]`"
---

`AllowDamageOnSelf` is a Phobos key.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
AllowDamageOnSelf=yes
```
