---
key: PowerDelta.Show
summary: "With no, the sidebar does not show the power surplus counter, even for a player who turned the counters on."
see_also: ["system:sidebar", "system:power", "ShowSidebarCounters", "PowerDelta.Force", "PowerDelta.ConditionYellow", "PowerDelta.ConditionRed"]
when_omitted:
  kind: value
  value: "yes"
---

PowerDelta.Show is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. Here it decides only whether the power surplus counter is allowed: the counter shows for a player who turned on [`ShowSidebarCounters`](/keys/showsidebarcounters/), unless this key is `no`. Without the key the counter is allowed, so the option works with stock data. Phobos shows the counter for every player when this key is `yes`; to do that here, set [`PowerDelta.Force=yes`](/keys/powerdelta.force/), which wins over `no`. The difference is visual only and changes nothing in the game itself. The counter shows the power made minus the power used by the local player, with a plus sign for zero or more, and changes colour as the load grows. [The power and harvester counters](/systems/sidebar/#the-power-and-harvester-counters) gives the colours and where it is drawn.

```ini title="UIMD.INI"
[Sidebar]
PowerDelta.Show=no
```
