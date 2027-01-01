---
key: RoofProductionAnim
summary: "The animation this factory plays as a unit leaves through its roof."
see_also: [ProductionAnim]
when_omitted:
  kind: value
  value: "the value of `ProductionAnim`"
---

`RoofProductionAnim` is a Phobos key. It replaces `ProductionAnim` for flying vehicles and soldiers. `RoofProductionAnimDamaged` and `RoofProductionAnimGarrisoned` name its versions for a damaged and a garrisoned factory. The position, sorting and power keys of `ProductionAnim` have versions of this name too, and each one left out keeps the value of its `ProductionAnim` key.

```ini title="artmd.ini"
[GAWEAP]
RoofProductionAnim=MYROOF_A
RoofProductionAnimY=-40
```
