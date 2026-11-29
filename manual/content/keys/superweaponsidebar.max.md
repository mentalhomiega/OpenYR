---
key: SuperWeaponSidebar.Max
summary: "The most cameos in the first column of the superweapon sidebar; 0 fits as many as the screen height holds."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons", "SuperWeaponSidebar.Pyramid"]
when_omitted:
  kind: value
  value: "0"
---

SuperWeaponSidebar.Max is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. The first column never holds more cameos than fit between the top of the map area and the command bar, so a larger value has the same effect as 0. Other columns follow [`SuperWeaponSidebar.Pyramid`](/keys/superweaponsidebar.pyramid/).

```ini title="UIMD.INI"
[Sidebar]
SuperWeaponSidebar.Max=5
```
