---
key: SpyEffect.SuperWeaponPermanent
summary: "Makes the super weapon a spy wins from this structure a lasting one."
see_also: [SpyEffect.SuperWeapon, SpyEffect.Custom, "system:capture"]
when_omitted:
  kind: value
  value: "no"
---

`SpyEffect.SuperWeaponPermanent` is an Ares key for a structure with [`SpyEffect.SuperWeapon`](/keys/spyeffect.superweapon/). With yes, the spy's house gains the super weapon uncharged; it charges as usual, stays after it fires and needs no structure to keep it. With no, the default, the house gets one charged shot.

```ini title="rulesmd.ini"
[NAPSIS] ; a BuildingType
SpyEffect.Custom=yes
SpyEffect.SuperWeapon=ParaDropSpecial
SpyEffect.SuperWeaponPermanent=yes
```
