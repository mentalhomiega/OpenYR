---
key: Crit.Chance
summary: "The chance, from 0 to 1, that the warhead deals a critical hit where its projectile bursts."
see_also: ["system:critical-hits", "Crit.ExtraDamage", "Crit.ApplyChancePerTarget"]
when_omitted:
  kind: value
  value: "0"
---

`Crit.Chance` is a Phobos key. Write it as `25%` or `0.25`. Above 0, the warhead's projectile rolls for a critical hit when it bursts, and each object it reaches that can take one gets [`Crit.ExtraDamage`](/keys/crit.extradamage/) or a [`Crit.Warhead`](/keys/crit.warhead/). At 0 no roll is made. [Critical hits](/systems/critical-hits/) describes the whole process.

```ini title="rulesmd.ini"
[MyArmorPiercer] ; example Warhead
Crit.Chance=25%
Crit.ExtraDamage=100
```
