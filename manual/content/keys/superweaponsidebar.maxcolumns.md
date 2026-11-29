---
key: SuperWeaponSidebar.MaxColumns
summary: "The most columns the superweapon sidebar uses; 0 uses as many as fit in a third of the map area."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons", "SuperWeaponSidebar.Pyramid"]
when_omitted:
  kind: value
  value: "0"
---

SuperWeaponSidebar.MaxColumns is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. The sidebar never uses more columns than fit in a third of the map area's width, so a larger value has the same effect as 0. A cameo that fits in none of the columns is not shown.

```ini title="UIMD.INI"
[Sidebar]
SuperWeaponSidebar.MaxColumns=2
```
