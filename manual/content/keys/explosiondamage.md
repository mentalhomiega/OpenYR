---
key: ExplosionDamage
summary: "The damage a tiberium chain reaction does in a cell of this tiberium."
see_also: [TiberiumExplosionDamage, Debris.Chance, TiberiumChainReaction, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`[CombatDamage]` `TiberiumExplosionDamage`."
---

`ExplosionDamage` is an Ares key for a tiberium type in `[Tiberiums]`. When an animation with [`TiberiumChainReaction=yes`](/keys/tiberiumchainreaction/) plays in a cell of this tiberium, the blast there does this much damage, in place of [`TiberiumExplosionDamage`](/keys/tiberiumexplosiondamage/). A value below 0 leaves the `[CombatDamage]` value in charge.

```ini title="rulesmd.ini"
[Cruentus] ; a tiberium type
ExplosionDamage=250
```
