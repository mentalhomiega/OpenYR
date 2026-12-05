---
key: PowerDelta.ConditionRed
summary: "The share of the power made that the power used must exceed for the power counter to turn red."
see_also: ["system:sidebar", "system:power", "PowerDelta.Show", "PowerDelta.ConditionYellow"]
when_omitted:
  kind: value
  value: "100%"
---

PowerDelta.ConditionRed is a Phobos key. Set it in `[Sidebar]` of UIMD.INI, as a percentage such as `100%` or a fraction such as `1.0`. The [power counter](/systems/sidebar/#the-power-and-harvester-counters) is red while the power used is above this share of the power made. At the default 100% it turns red when the base has a power shortage. With no power made, any use is red.

```ini title="UIMD.INI"
[Sidebar]
PowerDelta.ConditionRed=90%
```
