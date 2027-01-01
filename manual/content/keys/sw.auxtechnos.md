---
key: SW.AuxTechnos
summary: "Lists the object types of which a house must own one to have this superweapon."
see_also: [SW.NegTechnos, SW.AuxBuildings]
when_omitted:
  kind: value
  value: "no object is needed"
---

`SW.AuxTechnos` is a Phobos key. The list may name structures, vehicles, soldiers and aircraft. Owning one object of any listed type is enough. The house still needs the structure that grants the weapon, unless [`SW.AlwaysGranted`](/keys/sw.alwaysgranted/) is set. The weapon goes away while no such object is left.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SW.AuxTechnos=GAPILE,MTNK
```
