---
key: Wave.IsHouseColor
summary: "With yes, a wave of this weapon adds the firer's house colour to the pixels it covers."
see_also: ["Wave.Color", "Wave.Intensity", IsSonic, IsMagBeam]
when_omitted:
  kind: value
  value: "no"
---

`Wave.IsHouseColor=yes` makes the weapon's sonic, magnetron or laser wave add the red, green and blue of the colour its owner's house lasers use, in place of [`Wave.Color`](/keys/wave.color/#scope-weapontype). As with `Wave.Color`, the stock intensity is dropped unless [`Wave.Intensity`](/keys/wave.intensity/#scope-weapontype) is set. An Ares key.

```ini title="rulesmd.ini"
[MyWave] ; example WeaponType
IsSonic=yes
Wave.IsHouseColor=yes
```
