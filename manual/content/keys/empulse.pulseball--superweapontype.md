---
key: EMPulse.PulseBall
scope: superweapontype
summary: "Names the animation a cannon plays before it fires."
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: "PULSBALL"
---

The animation plays at the cannon's mounting once the cannon faces the target. `none` plays no animation. `PULSBALL` is used when the key is left out or names an unknown animation, and nothing plays when the rules define no `PULSBALL`.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
EMPulse.PulseBall=PULSBALL
```
