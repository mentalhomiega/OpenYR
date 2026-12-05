---
key: SuperWeaponSidebarKeysEnabled
summary: "With yes, the commands that fire the first ten weapons of the superweapon sidebar are listed and work."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: "no"
---

SuperWeaponSidebarKeysEnabled is a Phobos key in `[GlobalControls]`. With `yes`, the commands [`SuperWeaponSidebarFire1`](/commands/superweaponsidebarfire1/) to `SuperWeaponSidebarFire10` appear in the keyboard settings and act. Without it they are not listed and do nothing, even when a key is bound to one. They need [`SuperWeaponSidebar`](/keys/superweaponsidebar/) to be on as well.

```ini title="rulesmd.ini"
[GlobalControls]
SuperWeaponSidebarKeysEnabled=yes
```
