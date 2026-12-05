---
key: HarvesterCounter.Show
summary: "With no, the sidebar does not show the harvester counter, even for a player who turned the counters on."
see_also: ["system:sidebar", "system:power", "ShowSidebarCounters", "HarvesterCounter.Force", "HarvesterCounter.Label", "HarvesterCounter.ConditionYellow", "HarvesterCounter.ConditionRed"]
when_omitted:
  kind: value
  value: "yes"
---

HarvesterCounter.Show is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. Here it decides only whether the harvester counter is allowed: the counter shows for a player who turned on [`ShowSidebarCounters`](/keys/showsidebarcounters/), unless this key is `no`. Without the key the counter is allowed, so the option works with stock data. Phobos shows the counter for every player when this key is `yes`; to do that here, set [`HarvesterCounter.Force=yes`](/keys/harvestercounter.force/), which wins over `no`. The difference is visual only and changes nothing in the game itself. The counter reads `active/total`. [The power and harvester counters](/systems/sidebar/#the-power-and-harvester-counters) gives the colours and where it is drawn.

```ini title="UIMD.INI"
[Sidebar]
HarvesterCounter.Show=no
```
