---
key: SuperWeaponSidebar.Pyramid
summary: "With yes, each column of the superweapon sidebar holds one cameo fewer than the column before it; with no, every column holds as many as the first."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons", "SuperWeaponSidebar.Max", "SuperWeaponSidebar.MaxColumns"]
when_omitted:
  kind: value
  value: "yes"
---

SuperWeaponSidebar.Pyramid is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. The first column holds [`SuperWeaponSidebar.Max`](/keys/superweaponsidebar.max/) cameos or the number that fits the screen height. With `yes` each further column holds one fewer, so a first column of four gives columns of four, three, two and one; with `no` each holds the same number as the first. Cameos fill the columns in order from the first, and a cameo that fits in none of the columns the area allows is not shown. [The superweapon sidebar](/systems/sidebar/#the-superweapon-sidebar) gives the full layout.

```ini title="UIMD.INI"
[Sidebar]
SuperWeaponSidebar.Pyramid=no
```
