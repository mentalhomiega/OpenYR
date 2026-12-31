---
key: RepairBaseNodes
scope: house-per-scenario
summary: "Whether this computer house repairs the structures it builds during a campaign mission, for each difficulty."
see_also: [IQ, "system:ai-base-building"]
when_omitted:
  kind: value
  value: "the [Basic] value"
---

In a campaign mission, a structure that a computer house rebuilds from its base plan or receives from a superweapon is normally never repaired. This Phobos key turns the repair on: the value lists yes or no for Easy, Normal and Hard, in that order. A difficulty the list does not reach takes the [`[Basic]` value](/keys/repairbasenodes/#scope-global-rules).

Structures placed by the map keep the repair setting of their own map entry. Outside a campaign the key has no effect, as every computer house repairs there.

```ini title="map file"
[Russians House]
RepairBaseNodes=no,yes,yes ; Normal and Hard
```
