---
key: Wave.IsBigLaser
scope: weapontype
summary: "With yes, each shot of this weapon draws the narrower of the two Ares laser waves."
see_also: ["Wave.IsLaser", IsBigLaser, "Wave.Color"]
when_omitted:
  kind: value
  value: "no"
---

`Wave.IsBigLaser=yes` draws the same laser wave as [`Wave.IsLaser=yes`](/keys/wave.islaser/#scope-weapontype), with the band 68 leptons wide instead of 88, so despite its name it is the narrower of the two. A weapon that sets both draws only the `Wave.IsLaser` band. The key also sets [`IsBigLaser`](/keys/isbiglaser/), and the one written last decides that value. `IsBigLaser=yes` itself draws no wave. An Ares key.

```ini title="rulesmd.ini"
[MyNarrowLaserWave] ; example WeaponType
Projectile=Invisible
Wave.IsBigLaser=yes
```
