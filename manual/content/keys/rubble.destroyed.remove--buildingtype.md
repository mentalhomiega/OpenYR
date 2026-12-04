---
key: Rubble.Destroyed.Remove
scope: buildingtype
summary: "With yes, a destroyed structure of this type leaves nothing in its place, whatever Rubble.Destroyed names."
see_also: ["Rubble.Destroyed", "Rubble.Destroyed.Anim", LeaveRubble]
when_omitted:
  kind: value
  value: "no"
---

`Rubble.Destroyed.Remove=yes` puts no structure in the destroyed structure's place, even when [`Rubble.Destroyed`](/keys/rubble.destroyed/#scope-buildingtype) names one, and leaves no [`LeaveRubble`](/keys/leaverubble/) ruins. [`Rubble.Destroyed.Anim`](/keys/rubble.destroyed.anim/#scope-buildingtype) still plays. An Ares key.

```ini title="rulesmd.ini"
[MYBUNKERRUINS] ; example BuildingType
Rubble.Destroyed.Remove=yes
Rubble.Destroyed.Anim=FIRE3
```
