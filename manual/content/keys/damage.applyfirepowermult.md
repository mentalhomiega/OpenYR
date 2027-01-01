---
key: Damage.ApplyFirepowerMult
summary: "Whether the firepower bonuses of the object that made the animation multiply its damage."
see_also: [Damage.DealtByInvoker, "system:animation-settings"]
when_omitted:
  kind: value
  value: "`AnimDamage.ApplyFirepowerMult` in `[CombatDamage]`"
---

`Damage.ApplyFirepowerMult` is a Phobos key. It works with `Damage.DealtByInvoker=yes`.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
Damage.ApplyFirepowerMult=yes
```
