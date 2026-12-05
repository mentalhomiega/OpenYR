---
key: ExtraWarheads.RollChances
summary: "Random rolls that each pick one of this weapon's ExtraWarheads instead of setting them all off."
see_also: [ExtraWarheads, ExtraWarheads.RandomWeights, ExtraWarheads.DetonationChances]
when_omitted:
  kind: value
  value: "none: every listed warhead goes off"
---

`ExtraWarheads.RollChances` is a Phobos key: a comma-separated list of chances, written as `50%` or `0.5`. With the key set, a burst no longer sets off every entry of [`ExtraWarheads`](/keys/extrawarheads/). Instead each chance is one roll, made in turn. A roll that succeeds picks one warhead by the weights in [`ExtraWarheads.RandomWeights<n>`](/keys/extrawarheads.randomweights/), where `<n>` is the roll's place in the list counted from 0, and that warhead then goes off on its own [`ExtraWarheads.DetonationChances`](/keys/extrawarheads.detonationchances/) entry. A roll with no weights or with every weight at 0 picks nothing.

```ini title="rulesmd.ini"
[MyLuckyShell] ; example WeaponType
ExtraWarheads=Fire,EMPWH,PoisonWH
ExtraWarheads.RollChances=100%,25%
ExtraWarheads.RandomWeights0=1,1,1 ; the first roll always picks one of the three
ExtraWarheads.RandomWeights1=0,0,1 ; the second, one time in four, adds poison
```
