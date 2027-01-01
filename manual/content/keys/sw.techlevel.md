---
key: SW.TechLevel
summary: "The tech level a house needs to have this superweapon."
see_also: [SW.AuxTechnos]
when_omitted:
  kind: value
  value: "0"
---

`SW.TechLevel` is a Phobos key. A house below the level does not get the weapon, whatever structures it owns.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SW.TechLevel=8
```
