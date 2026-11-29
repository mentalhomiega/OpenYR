---
key: Interceptor
scope: aircrafttype
summary: "With yes, the object shoots at Interceptable projectiles in its guard range."
see_also: ["system:interception", "Interceptable", "Interceptor.GuardRange"]
when_omitted:
  kind: value
  value: "no"
---

`Interceptor` is a Phobos key. An `Interceptor=yes` object looks for [`Interceptable`](/keys/interceptable/) projectiles within [`Interceptor.GuardRange`](/keys/interceptor.guardrange/) and shoots at one with its [`Interceptor.Weapon`](/keys/interceptor.weapon/) when it has no other target. [Projectile interception](/systems/interception/) describes the whole process.

```ini title="rulesmd.ini"
[MyPointDefense] ; example BuildingType
Interceptor=yes
Interceptor.GuardRange=6
Interceptor.Weapon=0
```
