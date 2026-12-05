---
key: Crit.ExtraDamage.ApplyFirepowerMult
scope: warheadtype
summary: "With yes, a critical hit's damage is multiplied by the firer's firepower bonuses."
see_also: ["system:critical-hits"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Crit.ExtraDamage.ApplyFirepowerMult, which is no by default."
---

With `yes`, [`Crit.ExtraDamage`](/keys/crit.extradamage/) is multiplied by the firer's house and object firepower, attached effects and veteran firepower as they stand when the projectile bursts, and the fraction is dropped. A projectile whose firer is gone deals the plain damage. See [The extra damage](/systems/critical-hits/#the-extra-damage).
