---
key: AffectsAllies
summary: "With no, the warhead does nothing to objects of its attacker's allies."
see_also: [Verses, "system:warheads"]
when_omitted:
  kind: value
  value: "yes"
---

An `AffectsAllies=no` warhead [does no damage](/systems/warheads/#what-the-target-loses) to a vehicle, infantryman, aircraft or structure whose owner the credited attacker's house counts as an ally, including the attacker's own house unless [`AffectsOwner`](/keys/affectsowner/) says otherwise. Forced damage is affected too. Damage with no credited attacker is not.

```ini title="rulesmd.ini"
[MyPsiWave] ; example Warhead
AffectsAllies=no
```
