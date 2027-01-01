---
key: SW.NegTechnos
summary: "Lists the object types that take this superweapon away from a house that owns one."
see_also: [SW.AuxTechnos, SW.NegBuildings]
when_omitted:
  kind: value
  value: "no object takes it away"
---

`SW.NegTechnos` is a Phobos key. The list may name structures, vehicles, soldiers and aircraft. The weapon comes back once the last such object is gone.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SW.NegTechnos=DOG
```
