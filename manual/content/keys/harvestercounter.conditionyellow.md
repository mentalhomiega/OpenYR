---
key: HarvesterCounter.ConditionYellow
summary: "The share of all harvesters that must be at work, or fewer, for the harvester counter to turn yellow."
see_also: ["system:sidebar", "system:power", "HarvesterCounter.Show", "HarvesterCounter.ConditionRed"]
when_omitted:
  kind: value
  value: "99%"
---

HarvesterCounter.ConditionYellow is a Phobos key. Set it in `[Sidebar]` of UIMD.INI, as a percentage such as `99%` or a fraction such as `0.99`. The [harvester counter](/systems/sidebar/#the-power-and-harvester-counters) is yellow while the harvesters at work are this share of all harvesters or fewer, and red once [`HarvesterCounter.ConditionRed`](/keys/harvestercounter.conditionred/) is reached. At the default it is yellow as soon as one harvester is idle.

```ini title="UIMD.INI"
[Sidebar]
HarvesterCounter.ConditionYellow=80%
```
