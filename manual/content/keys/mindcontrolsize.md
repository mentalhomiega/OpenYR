---
key: MindControlSize
summary: "How many control slots this object fills when a controller that counts sizes takes it."
see_also: [MindControl.IgnoreSize, "system:mind-control"]
when_omitted:
  kind: value
  value: "1"
---

`MindControlSize` is a Phobos key. A controller whose [`MindControl.IgnoreSize`](/keys/mindcontrol.ignoresize/#scope-aircrafttype) is `no` counts each unit it holds as this many of its control slots, so a large unit can fill a controller on its own. A controller cannot take a unit whose size is more than all of its slots. A controller that ignores sizes, the default, counts every unit as one slot.

```ini title="rulesmd.ini"
[MyHeavyTank] ; example VehicleType
MindControlSize=2
```
