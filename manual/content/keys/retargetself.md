---
key: RetargetSelf
summary: "With no, a bomblet from a splitting projectile never picks the firer as its new target."
see_also: [RetargetAccuracy, Splits, Cluster]
when_omitted:
  kind: value
  value: "yes"
---

With `RetargetSelf=no`, the firer is left out of the candidate list that a [`Splits=yes`](/keys/splits/) projectile's bomblets draw new targets from, so no bomblet aims at the firer itself. [`RetargetAccuracy`](/keys/retargetaccuracy/) describes the draw. The firer's other units and its allies stay on the list. A random cell added to pad the list can still be the firer's cell, so a firer close to its target can still be hit. An Ares key.

```ini title="rulesmd.ini"
[MYCLUSTERSHELL] ; a projectile
Splits=yes
Cluster=6
RetargetAccuracy=0.5
RetargetSelf=no
AirburstWeapon=MyBomblet
```
