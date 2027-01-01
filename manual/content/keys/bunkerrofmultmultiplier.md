---
key: BunkerROFMultMultiplier
summary: "The factor for the firing rate of a vehicle in this tank bunker."
see_also: [BunkerROFMultiplier, BunkerDamageMultiplier]
when_omitted:
  kind: value
  value: "the value of `BunkerROFMultiplier` in `[CombatDamage]`"
---

`BunkerROFMultMultiplier` is a Phobos key. A higher value means less time between shots. Phobos spells the key with the doubled `Mult`.

```ini title="rulesmd.ini"
[NATBNK]
BunkerROFMultMultiplier=1.5
```
