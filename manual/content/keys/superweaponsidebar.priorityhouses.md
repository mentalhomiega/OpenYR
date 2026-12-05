---
key: SuperWeaponSidebar.PriorityHouses
summary: "The countries for which this superweapon is listed before the others in the superweapon sidebar."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: ""
---

SuperWeaponSidebar.PriorityHouses is a Phobos key of a superweapon type. It lists countries by name, separated by commas. When the local player's country is in the list, the weapon goes ahead of the weapons that do not name it; weapons in the same group keep the order of the second tab.

```ini title="rulesmd.ini"
[MyNukeSpecial] ; example SuperWeaponType
SuperWeaponSidebar.PriorityHouses=Russians,Confederation
```
