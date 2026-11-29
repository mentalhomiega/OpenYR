---
key: RetargetSelf
summary: "Whether a bomblet from a splitting projectile can pick the carrier's firer as its target."
see_also: [RetargetAccuracy, RetargetSelf.Probability, Splits]
when_omitted:
  kind: value
  value: "yes"
---

With `no`, the firer is left out of the candidate list that [`RetargetAccuracy`](/keys/retargetaccuracy/) describes, so a bomblet that draws a new target never aims at it. Its splash can still reach the firer. Ares and Phobos both read this key on a [`Splits=yes`](/keys/splits/) projectile.

A random cell added to pad the list can still be the firer's cell, so a firer close to its target can still be hit.

```ini title="rulesmd.ini"
[MYCLUSTERSHELL] ; a projectile
Splits=yes
Cluster=6
RetargetAccuracy=0.5
RetargetSelf=no
AirburstWeapon=MyBomblet
```
