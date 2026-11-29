---
key: SuperWeaponSidebar.Interval
summary: "The pixels between one column of the superweapon sidebar and the next."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: "0"
---

SuperWeaponSidebar.Interval is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. Each column is 60 pixels wide, and this many pixels separate it from the next column. A negative value counts as 0. The value also decides how many columns fit in the third of the map area that the superweapon sidebar may use.

```ini title="UIMD.INI"
[Sidebar]
SuperWeaponSidebar.Interval=4
```
