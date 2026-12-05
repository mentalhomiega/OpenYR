---
key: SuperWeaponSidebar.AllowByDefault
summary: "Whether a superweapon is listed in the superweapon sidebar when its own SuperWeaponSidebar.Allow does not say."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons", "SuperWeaponSidebar.Allow"]
when_omitted:
  kind: value
  value: "yes"
---

SuperWeaponSidebar.AllowByDefault is a Phobos key in `[AudioVisual]`. Set `no` to list only the weapons that say `SuperWeaponSidebar.Allow=yes`.

```ini title="rulesmd.ini"
[AudioVisual]
SuperWeaponSidebar.AllowByDefault=no
```
