---
key: PowerDelta.Show
summary: "Shows the power surplus counter to every player with yes, and hides it with no."
see_also: ["system:sidebar", "system:power", "ShowSidebarCounters", "PowerDelta.Force", "PowerDelta.ConditionYellow", "PowerDelta.ConditionRed"]
when_omitted:
  kind: value
  value: "yes"
---

PowerDelta.Show is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. With `yes`, every player has the counter, unless `ShowPowerDelta=no` stands in `[Phobos]` of the player's settings file. With `no`, nobody has it, unless [`PowerDelta.Force=yes`](/keys/powerdelta.force/) asks for it. Without the key, a player has it with [`ShowSidebarCounters`](/keys/showsidebarcounters/), so the option works with stock data. The key changes nothing in the game itself. The counter shows the power made minus the power used by the local player, with a plus sign for zero or more, and changes colour as the load grows. [The power and harvester counters](/systems/sidebar/#the-power-and-harvester-counters) gives the colours and where it is drawn.

```ini title="UIMD.INI"
[Sidebar]
PowerDelta.Show=no
```
