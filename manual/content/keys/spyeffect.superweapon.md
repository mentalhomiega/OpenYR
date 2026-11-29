---
key: SpyEffect.SuperWeapon
summary: "The super weapon a spy's house gains when the spy gets into this structure."
see_also: [SpyEffect.SuperWeaponPermanent, SpyEffect.Custom, "system:capture"]
when_omitted:
  kind: value
  value: "none"
---

`SpyEffect.SuperWeapon` is an Ares key for a structure with [`SpyEffect.Custom=yes`](/keys/spyeffect.custom/). When an enemy spy gets in, the spy's house gains this super weapon, ready to fire once, and loses it after that shot, as a super weapon crate gives one. With [`SpyEffect.SuperWeaponPermanent=yes`](/keys/spyeffect.superweaponpermanent/) it gains a lasting one instead. A house that already has the super weapon keeps the one it has. The Ares documentation warns that not every super weapon type may work this way.

```ini title="rulesmd.ini"
[NAPSIS] ; a BuildingType
SpyEffect.Custom=yes
SpyEffect.SuperWeapon=ParaDropSpecial
```
