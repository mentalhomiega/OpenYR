---
key: DamageSparks
summary: "Lets a damaged object throw sparks from its spark particle systems."
see_also: [DamageParticleSystems, DamageSparksParticleSystems, Cyborg]
when_omitted:
  kind: computed
  note: "The `Cyborg` value for an infantry type, else no."
---

`DamageSparks` is an Ares key for any infantry, vehicle, aircraft or structure type. With yes, an object of the type below the [`ConditionYellow`](/keys/conditionyellow/) health level may start a spark particle system from its [`DamageParticleSystems`](/keys/damageparticlesystems/), at the `ConditionYellowSparkingProbability` or `ConditionRedSparkingProbability` chance each frame. Without Ares only `Cyborg=yes` infantry throw sparks; an infantry type that writes `DamageSparks` follows the key whatever its `Cyborg`.

```ini title="rulesmd.ini"
[HTNK] ; a VehicleType
DamageSparks=yes
```
