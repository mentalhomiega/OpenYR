---
key: Damage.DealtByInvoker
summary: "Whether the damage of the animation comes from the object that made it."
see_also: [Damage.ApplyFirepowerMult, "system:animation-settings"]
when_omitted:
  kind: value
  value: "`AnimDamage.DealtByInvoker` in `[CombatDamage]`"
---

`Damage.DealtByInvoker` is a Phobos key. That is the firer of a warhead, the destroyed object of a `DestroyAnim`, or the object the animation is on. When the object is gone, its house still gets the credit.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
Damage.DealtByInvoker=yes
```
