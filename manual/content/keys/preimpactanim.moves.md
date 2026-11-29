---
key: PreImpactAnim.Moves
summary: "With yes, a projectile with this warhead goes off where its PreImpactAnim ends."
see_also: [PreImpactAnim]
when_omitted:
  kind: value
  value: "no"
---

`PreImpactAnim.Moves` is an Ares key for a warhead with a [`PreImpactAnim`](/keys/preimpactanim/). With `PreImpactAnim.Moves=yes`, the waiting projectile keeps to the animation's position while it plays, and when the animation ends the blast goes off there, aimed at the cell the animation ended on. It matters only for an animation that moves while it plays; with one that stands still, the blast goes off where the projectile hit, as without the key.

```ini title="rulesmd.ini"
[MyChargeWH] ; example WarheadType
PreImpactAnim=MyRollingCharge
PreImpactAnim.Moves=yes
```
