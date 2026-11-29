---
key: HarvesterCounter.Force
scope: ui-controls
label: Force the harvester counter on
see_also: [ShowSidebarCounters, HarvesterCounter.Show, "system:sidebar"]
when_omitted:
  kind: value
  value: "no"
---

`HarvesterCounter.Force=yes` shows the harvester counter whatever the player's [`ShowSidebarCounters`](/keys/showsidebarcounters/) says, and whatever HarvesterCounter.Show says. A mod uses it when its sidebar is built around the counter. Without it the counter shows only for a player who turned the option on. The key is a presentation switch for the local screen and changes nothing in the game itself.

Set it in `[Sidebar]` of UIMD.INI. A file in a mod's folder named UIMD.INI replaces the whole file, so a mod or map pack that wants only this switch can set it in the rules instead, as [the global rules scope](/keys/harvestercounter.force/#scope-global-rules) describes. The force is on when UIMD.INI or the rules set it.

```ini title="UIMD.INI"
[Sidebar]
HarvesterCounter.Force=yes
```

[The power and harvester counters](/systems/sidebar/#the-power-and-harvester-counters) says where the counter is drawn.
