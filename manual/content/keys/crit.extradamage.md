---
key: Crit.ExtraDamage
summary: "The damage a critical hit adds to each object it lands on."
see_also: ["system:critical-hits", "Crit.Chance", "Crit.ExtraDamage.ApplyFirepowerMult"]
when_omitted:
  kind: value
  value: "0"
---

Without [`Crit.Warhead`](/keys/crit.warhead/), the object takes this damage with the projectile's own warhead, adjusted by its `Verses`, before the burst's normal damage. With `Crit.Warhead`, this is the damage that warhead goes off with. See [The extra damage](/systems/critical-hits/#the-extra-damage).
