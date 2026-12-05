---
key: SuperWeaponSidebar
summary: "With yes, the player's superweapon cameos also appear in columns at the left edge of the map area."
see_also: ["SuperWeaponSidebar.Pyramid", "SuperWeaponSidebar.Max", "SuperWeaponSidebar.MaxColumns", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: "no"
---

SuperWeaponSidebar is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. With `yes`, the weapons the player has been granted are drawn as cameos in columns over the left of the map, in the classic and the modern interface, and a click or hotkey on one acts as a click on its cameo on the second tab. The cameos stay on that tab too. Without the key nothing is drawn, no click is taken and the hotkeys do nothing. [The superweapon sidebar](/systems/sidebar/#the-superweapon-sidebar) describes which weapons are listed, how the columns are laid out and the keys that shape them.

```ini title="UIMD.INI"
[Sidebar]
SuperWeaponSidebar=yes
```
