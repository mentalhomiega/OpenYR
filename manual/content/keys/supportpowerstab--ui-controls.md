---
key: SupportPowersTab
scope: ui-controls
label: Force the support powers tab on or off
see_also: [SupportPowersTab, "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: "auto, so the player decides"
---

`SupportPowersTab=yes` puts superweapons and support powers on a tab of their own in the modern sidebar for every player, whatever the player's [`SupportPowersTab`](/keys/supportpowerstab/#scope-client-settings) option says. `no` keeps them on the defense tab for every player. Any other value, such as `auto`, and a missing key leave the choice to the player. A mod uses `yes` when its missions grant many support powers, and `no` when its sidebar art or layout has no room for a fifth tab.

Set it in `[Sidebar]` of UIMD.INI. A file in a mod's folder named UIMD.INI replaces the whole file, so a mod or map pack that wants only this switch can set it in the rules instead, as [the global rules scope](/keys/supportpowerstab/#scope-global-rules) describes. When both name the key, the rules win. The classic interface has no fifth tab, so the key changes nothing there. It is a presentation switch for the local screen and changes nothing in the game itself.

```ini title="UIMD.INI"
[Sidebar]
SupportPowersTab=yes
```

[The tabs](/systems/sidebar/#the-tabs) describes what each tab lists.
