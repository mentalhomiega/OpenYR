---
key: SuperWeaponSidebar.RequiredHouses
summary: "The countries for which this superweapon may be listed in the superweapon sidebar."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: ""
---

SuperWeaponSidebar.RequiredHouses is a Phobos key of a superweapon type. It lists countries by name, separated by commas. When the list is not empty, the weapon is listed only while the local player's country is in it. An empty list lists the weapon for every country. The key does not change who can own the weapon; [`SW.RequiredHouses`](/keys/sw.requiredhouses/) does that.

```ini title="rulesmd.ini"
[MyNukeSpecial] ; example SuperWeaponType
SuperWeaponSidebar.RequiredHouses=Russians
```
