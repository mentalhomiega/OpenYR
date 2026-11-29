---
key: PowerDelta.Show
summary: "With yes, the sidebar shows the power surplus as a number beside the credits."
see_also: ["system:sidebar", "system:power", "PowerDelta.ConditionYellow", "PowerDelta.ConditionRed"]
when_omitted:
  kind: value
  value: "no"
---

PowerDelta.Show is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. The counter shows the power made minus the power used by the local player, with a plus sign for zero or more, and changes colour as the load grows. [The power and harvester counters](/systems/sidebar/#the-power-and-harvester-counters) gives the colours and where it is drawn.

```ini title="UIMD.INI"
[Sidebar]
PowerDelta.Show=yes
```
