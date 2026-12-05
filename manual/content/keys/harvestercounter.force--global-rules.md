---
key: HarvesterCounter.Force
scope: global-rules
label: Force the harvester counter on from the rules or a map
see_also: [ShowSidebarCounters, HarvesterCounter.Show, "system:sidebar"]
when_omitted:
  kind: value
  value: "no"
---

`HarvesterCounter.Force=yes` shows the harvester counter whatever the player's [`ShowSidebarCounters`](/keys/showsidebarcounters/) says, and whatever [`HarvesterCounter.Show`](/keys/harvestercounter.show/) says. It is the same switch as [the UIMD.INI key](/keys/harvestercounter.force/#scope-ui-controls), for data that cannot carry a UIMD.INI.

The game reads `[Sidebar]` from the rules file, from a mod's rules overlay and from a map's own rule overrides, in that order, and the last file that names the key decides. A map pack that is a [mod folder](/using/mods/) can name a rules overlay in its `mod.ini`, and a single map can carry the section in its own file. The setting is kept in saved games with the rest of the rules, so a game loaded from a save keeps the counter forced. It has no effect on play.

```ini title="rules.ini"
[Sidebar]
HarvesterCounter.Force=yes
```
