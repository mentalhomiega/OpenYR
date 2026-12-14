---
key: SupportPowersTab
scope: client-settings
label: Separate tab for support powers
see_also: ["system:sidebar", "system:superweapons", SupportPowersTab, SuperWeaponSidebar]
when_omitted:
  kind: value
  value: "yes"
---

`SupportPowersTab=yes` lists superweapons and support powers on a fifth sidebar tab of their own, instead of on the defense tab. It is on by default, so a mission that grants many support powers does not crowd the defenses out of their tab. With `no`, the superweapon cameos stay on the defense tab, as in Yuri's Revenge.

Only the modern interface has the fifth tab. The classic sidebar has room for four tabs, so there the superweapons always stay on the defense tab. A mod can turn the tab on or off for every player with [`SupportPowersTab`](/keys/supportpowerstab/#scope-ui-controls) in `[Sidebar]` of UIMD.INI, the rules or a map, and that choice wins over this key. [The tabs](/systems/sidebar/#the-tabs) describes what each tab lists.

The **Separate tab for support powers** switch on the Debug tab of the settings sets the key. The tab shows only while [Debug mode](/keys/debugmode/) is on; a stored value still applies while it is hidden. The tab is a display choice for the local screen and does not change the game.

```ini title="RA2MD.INI"
[Options]
SupportPowersTab=no
```
