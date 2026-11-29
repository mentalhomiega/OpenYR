---
key: AirburstWeapon.ApplyFirepowerMult
scope: bullettype
summary: "With yes, the bomblets carry the AirburstWeapon's Damage times the firer's firepower."
see_also: ["system:projectile-flight"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] AirburstWeapon.ApplyFirepowerMult, which is no by default."
---

The firepower is that of the firer when the projectile bursts: its house, its own bonuses and its attached effects. Without a firer the bomblets carry the plain `Damage`. See [Phobos cluster keys](/systems/projectile-flight/#phobos-cluster-keys).
