---
key: DefaultSparkSystem
summary: "The particle system of the sparks from electric bolts, mind control overloads, parasites and deactivated vehicles."
see_also: ["Bolt.ParticleSystem", IsElectricBolt, "system:mind-control", "system:parasites", "system:particle-systems"]
when_omitted:
  kind: value
  value: none
---

The game starts this particle system in four places:

- where each [electric bolt](/keys/iselectricbolt/) ends, at its target, unless the weapon sets [`Bolt.ParticleSystem`](/keys/bolt.particlesystem/);
- five times around a mind controller each time an [overload](/systems/mind-control/) hurts it;
- on a vehicle or aircraft each time a [parasite](/systems/parasites/) inside it deals damage;
- on a deactivated vehicle, for example one stunned by an EM pulse, about once every 30 frames, within 100 leptons of it on each axis.

With the key unset, none of these makes sparks.

```ini title="rulesmd.ini"
[CombatDamage]
DefaultSparkSystem=SparkSys
```
