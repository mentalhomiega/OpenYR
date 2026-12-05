---
key: DamageSparksParticleSystems
summary: "The spark particle systems a damaged object picks from."
see_also: [DamageSparks, DamageParticleSystems, DamageSmokeParticleSystems]
when_omitted:
  kind: computed
  note: "The `DamageParticleSystems` entries with `BehavesLike=Spark`."
---

`DamageSparksParticleSystems` is an Ares key: a list of particle systems. An object whose type has [`DamageSparks=yes`](/keys/damagesparks/) picks one of them at random when it starts throwing sparks, in place of the Spark systems of its [`DamageParticleSystems`](/keys/damageparticlesystems/). The Ares documentation says only Smoke and Spark behaviours are fully supported here.

```ini title="rulesmd.ini"
[HTNK] ; a VehicleType
DamageSparks=yes
DamageSparksParticleSystems=SparkSys
```
