---
key: HarvesterCounter.Show
summary: "Shows the harvester counter to every player with yes, and hides it with no."
see_also: ["system:sidebar", "system:power", "ShowSidebarCounters", "HarvesterCounter.Force", "HarvesterCounter.Label", "HarvesterCounter.ConditionYellow", "HarvesterCounter.ConditionRed"]
when_omitted:
  kind: value
  value: "yes"
---

HarvesterCounter.Show is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. With `yes`, every player has the counter, unless `ShowHarvesterCounter=no` stands in `[Phobos]` of the player's settings file. With `no`, nobody has it, unless [`HarvesterCounter.Force=yes`](/keys/harvestercounter.force/) asks for it. Without the key, a player has it with [`ShowSidebarCounters`](/keys/showsidebarcounters/), so the option works with stock data. The key changes nothing in the game itself. The counter reads `active/total`. [The power and harvester counters](/systems/sidebar/#the-power-and-harvester-counters) gives the colours and where it is drawn.

```ini title="UIMD.INI"
[Sidebar]
HarvesterCounter.Show=no
```
