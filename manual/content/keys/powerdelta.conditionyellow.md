---
key: PowerDelta.ConditionYellow
summary: "The share of the power made that the power used must exceed for the power counter to turn yellow."
see_also: ["system:sidebar", "system:power", "PowerDelta.Show", "PowerDelta.ConditionRed"]
when_omitted:
  kind: value
  value: "75%"
---

PowerDelta.ConditionYellow is a Phobos key. Set it in `[Sidebar]` of UIMD.INI, as a percentage such as `75%` or a fraction such as `0.75`. The [power counter](/systems/sidebar/#the-power-and-harvester-counters) is yellow while the power used is above this share of the power made, and red once [`PowerDelta.ConditionRed`](/keys/powerdelta.conditionred/) is passed. A counter with no power made and none used is yellow whatever the value.

```ini title="UIMD.INI"
[Sidebar]
PowerDelta.ConditionYellow=60%
```
