---
key: ShieldType
scope: aircrafttype
summary: "The shield type an object of this type starts with."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "none"
---

`ShieldType` is a Phobos key. It gives every object of the type a shield of the named shield type, a second strength pool with its own armor that takes hits before the object does. A name that no section describes, or one whose [`Strength`](/keys/strength/#scope-shieldtype) is 0, gives no shield. [Shields](/systems/shields/) describes how shields work.

```ini title="rulesmd.ini"
[ShieldTypes]
0=LightBarrier

[LightBarrier] ; example ShieldType
Strength=200
Armor=special_1

[MYTANK] ; example VehicleType
ShieldType=LightBarrier
```
