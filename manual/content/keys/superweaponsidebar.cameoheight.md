---
key: SuperWeaponSidebar.CameoHeight
summary: "The pixels from the top of one superweapon sidebar cameo to the top of the next in its column."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: "48"
---

SuperWeaponSidebar.CameoHeight is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. A cameo is 48 pixels tall, so keep the value at 48 or more; a smaller value makes the cameos overlap and a click on the overlap goes to the upper one. A value below 1 counts as 1. A smaller value also fits more cameos in a column of the same height.

```ini title="UIMD.INI"
[Sidebar]
SuperWeaponSidebar.CameoHeight=52
```
