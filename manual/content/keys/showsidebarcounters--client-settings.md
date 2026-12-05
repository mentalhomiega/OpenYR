---
key: ShowSidebarCounters
scope: client-settings
label: Show power and harvester counters
see_also: [PowerDelta.Show, HarvesterCounter.Show, PowerDelta.Force, HarvesterCounter.Force, "system:sidebar"]
when_omitted:
  kind: value
  value: "no"
---

`ShowSidebarCounters=yes` shows the power surplus and the harvesters at work beside the credits. The counters are off by default, so the sidebar looks as it does in Yuri's Revenge until a player turns them on.

With the option on, a counter shows unless the mod's UIMD.INI says [`PowerDelta.Show=no`](/keys/powerdelta.show/) or [`HarvesterCounter.Show=no`](/keys/harvestercounter.show/) for it. A mod that says nothing about either shows both, so the option works with the stock data. A mod can show a counter for every player, whatever this key says, with [`PowerDelta.Force`](/keys/powerdelta.force/) or [`HarvesterCounter.Force`](/keys/harvestercounter.force/), and a force wins over `Show=no`. [The power and harvester counters](/systems/sidebar/#the-power-and-harvester-counters) describes the readouts.

The **Show power and harvester counters** checkbox in the game controls dialog, and in the options page of the classic menu style, sets the key. The counters are drawn on the local screen only and do not change the game.

```ini title="RA2MD.INI"
[Options]
ShowSidebarCounters=yes
```
