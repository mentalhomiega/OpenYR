---
key: HarvesterCounter.ConditionRed
summary: "The share of all harvesters that must be at work, or fewer, for the harvester counter to turn red."
see_also: ["system:sidebar", "system:power", "HarvesterCounter.Show", "HarvesterCounter.ConditionYellow"]
when_omitted:
  kind: value
  value: "50%"
---

HarvesterCounter.ConditionRed is a Phobos key. Set it in `[Sidebar]` of UIMD.INI, as a percentage such as `50%` or a fraction such as `0.5`. The [harvester counter](/systems/sidebar/#the-power-and-harvester-counters) is red while the harvesters at work are this share of all harvesters or fewer. With no harvesters at all it is red.

```ini title="UIMD.INI"
[Sidebar]
HarvesterCounter.ConditionRed=30%
```
