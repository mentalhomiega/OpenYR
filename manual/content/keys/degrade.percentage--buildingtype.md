---
key: Degrade.Percentage
scope: buildingtype
label: 'Structure low-power wear floor'
see_also: [Degrade.Amount, Degrade.Enabled, "system:low-power-degrade"]
when_omitted:
  kind: computed
  note: "`[General]` `Degrade.Percentage`."
---

```ini title="rulesmd.ini"
[GAPILE] ; a BuildingType
Degrade.Percentage=0.0
```

This structure type's own floor for [low-power structure wear](/systems/low-power-degrade/): it wears down only while its strength is above this share of its full strength. 1.0 spares it and 0.0 lets the wear destroy it. A value below 0 leaves the `[General]` value in charge.
