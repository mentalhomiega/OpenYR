---
key: RadHasOwner
scope: radiationtype
summary: "Whether the damage of the radiation counts for the house whose weapon left it."
see_also: [RadHasInvoker, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadHasOwner` is a Phobos key. The `AffectsAllies`, `AffectsOwner` and `AffectsEnemies` of the warhead then follow that house.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadHasOwner=yes
```
