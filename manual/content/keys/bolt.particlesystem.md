---
key: Bolt.ParticleSystem
summary: "The particle system an electric bolt of this weapon starts at its target end."
see_also: [IsElectricBolt, "Bolt.Color1", DefaultSparkSystem]
when_omitted:
  kind: computed
  note: '`[CombatDamage]` `DefaultSparkSystem`.'
---

`Bolt.ParticleSystem` is an Ares key for a weapon with [`IsElectricBolt=yes`](/keys/iselectricbolt/). Each bolt the weapon draws starts one particle system of this type where the bolt ends, at the target. Write `none` for no particle system; a name that matches no particle system also gives none. A weapon without the key starts the `DefaultSparkSystem` of `[CombatDamage]`.

```ini title="rulesmd.ini"
[MYTESLABOLT] ; a weapon
IsElectricBolt=yes
Bolt.ParticleSystem=none
```
