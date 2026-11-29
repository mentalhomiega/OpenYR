---
key: SuperWeaponSidebar.LeftOffset
summary: "The pixels from a superweapon sidebar column's left edge to its cameos."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: "0"
---

SuperWeaponSidebar.LeftOffset is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. It moves every cameo this many pixels to the right of its column's left edge, which is where the column's [backing pictures](/systems/sidebar/#the-superweapon-sidebar) are drawn. A column of backing pictures wider than a cameo uses it to centre the cameos.

```ini title="UIMD.INI"
[Sidebar]
SuperWeaponSidebar.LeftOffset=3
```
