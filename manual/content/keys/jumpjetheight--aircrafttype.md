---
key: JumpjetHeight
scope: aircrafttype
summary: "The height a jumpjet of this type cruises at."
see_also: [CruiseHeight]
when_omitted:
  kind: value
  value: "[JumpjetControls] CruiseHeight"
---

Sets the height in leptons a jumpjet of this type climbs to and flies at, as [`CruiseHeight`](/keys/cruiseheight/) describes. A type without the key uses `CruiseHeight` from `[JumpjetControls]`.

A jumpjet that cruises below 208 leptons does not count as flying for a weapon that asks for a flying target, but a blast above the ground near it still hits it.

```ini title="rulesmd.ini"
[JUMPJET] ; Rocketeer
JumpjetHeight=500
```
