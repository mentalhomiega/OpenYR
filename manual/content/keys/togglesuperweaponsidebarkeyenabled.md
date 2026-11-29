---
key: ToggleSuperWeaponSidebarKeyEnabled
summary: "With yes, the command that hides or shows the cameos of the superweapon sidebar is listed and works."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: "no"
---

ToggleSuperWeaponSidebarKeyEnabled is a Phobos key in `[GlobalControls]`. With `yes`, the command [`ToggleSuperWeaponSidebar`](/commands/togglesuperweaponsidebar/) appears in the keyboard settings and acts. Without it the command is not listed and does nothing, even when a key is bound to it.

```ini title="rulesmd.ini"
[GlobalControls]
ToggleSuperWeaponSidebarKeyEnabled=yes
```
