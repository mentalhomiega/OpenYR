---
key: ApplyPerTargetEffectsOnDetonate
scope: warheadtype
summary: "Whether the effects on targets come when the projectile bursts."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[CombatDamage]`"
---

`ApplyPerTargetEffectsOnDetonate` is a Phobos key. With `no` they come with the damage each target takes, so damage without a projectile brings them too.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
ApplyPerTargetEffectsOnDetonate=no
```
