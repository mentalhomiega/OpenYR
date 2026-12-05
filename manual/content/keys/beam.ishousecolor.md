---
key: Beam.IsHouseColor
summary: "With yes, this weapon's radiation beam is drawn in the firer's house colour."
see_also: [Beam.Color, IsRadBeam, IsHouseColor]
when_omitted:
  kind: value
  value: "no"
---

`Beam.IsHouseColor=yes` draws the beam of an [`IsRadBeam=yes`](/keys/isradbeam/) or `IsRadEruption=yes` weapon in the colour its owner's house lasers use, in place of [`Beam.Color`](/keys/beam.color/), `ChronoBeamColor` or `RadColor`. A prism tower's radiation support beam follows it too. An Ares key.

```ini title="rulesmd.ini"
[MyRadBeam] ; example WeaponType
IsRadBeam=yes
Beam.IsHouseColor=yes
```
