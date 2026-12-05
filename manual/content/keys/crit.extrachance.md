---
key: Crit.ExtraChance
summary: "A chance, from 0 to 1, added to the critical hit chance of the object's warheads while the effect works."
see_also: ["system:attached-effect-types", "Crit.Multiplier"]
when_omitted:
  kind: value
  value: "0"
---

Write it as `50%` or `0.5`. It is added after every `Crit.Multiplier`. The warhead still needs a critical hit to deal: a `Crit.ExtraDamage` above 0, a `Crit.Warhead` or a critical hit animation list. See [The chance](/systems/critical-hits/#the-chance).
