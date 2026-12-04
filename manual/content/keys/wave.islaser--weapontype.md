---
key: Wave.IsLaser
scope: weapontype
summary: "With yes, each shot of this weapon draws a straight, see-through laser band from the firer to the target."
see_also: ["Wave.IsBigLaser", "Wave.Color", "Wave.Intensity", "Wave.IsHouseColor", "Wave.ReverseAgainstVehicles", IsLaser, IsSonic]
when_omitted:
  kind: value
  value: "no"
---

`Wave.IsLaser=yes` draws a laser wave with every shot: a straight band 88 leptons wide, a little over a third of a cell, from the firer to the target, running on past each end by 5% of that distance. The band tints the pixels it covers instead of hiding them, so the ground and the target show through it, and structures in front of it hide it. It appears at full length and strength and fades out over 22 frames. It does not ripple like a sonic wave and deals no damage of its own; the weapon's projectile deals the damage as usual. An Ares key.

```ini title="rulesmd.ini"
[MyLaserWave] ; example WeaponType
Projectile=Invisible
Wave.IsLaser=yes
```

The band adds 64 red and 96 blue to each pixel, scaled by its strength, which starts at 160 out of 256: over dark ground it reads as violet. [`Wave.Color`](/keys/wave.color/#scope-weapontype), [`Wave.Intensity`](/keys/wave.intensity/#scope-weapontype) and [`Wave.IsHouseColor`](/keys/wave.ishousecolor/) change the colour, and the `Wave.ReverseAgainst` keys such as [`Wave.ReverseAgainstVehicles`](/keys/wave.reverseagainstvehicles/#scope-weapontype) draw it from the target back to the firer.

No band is drawn below the highest [detail level](/keys/detaillevel/#scope-client-settings), or for a shot at a target less than 240 leptons away. [`Wave.IsBigLaser`](/keys/wave.isbiglaser/#scope-weapontype) draws a narrower band in the same way; a weapon that sets both draws only the `Wave.IsLaser` band.
