---
key: DamageSmokeParticleSystems
summary: "The smoke particle systems an object picks from when a hit leaves it at yellow or red health."
see_also: [DamageParticleSystems, DamageSparksParticleSystems]
when_omitted:
  kind: computed
  note: "The `DamageParticleSystems` entries with `BehavesLike=Smoke`."
---

`DamageSmokeParticleSystems` is an Ares key: a list of particle systems. When a hit leaves an object below the [`ConditionYellow`](/keys/conditionyellow/) health level and it has no damage smoke yet, it picks one of them at random, in place of the Smoke systems of its [`DamageParticleSystems`](/keys/damageparticlesystems/). The Ares documentation says only Smoke and Spark behaviours are fully supported here.

```ini title="rulesmd.ini"
[HTNK] ; a VehicleType
DamageSmokeParticleSystems=SmallGreySSys
```
