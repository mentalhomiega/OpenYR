---
key: ReflectDamage.Warhead.Detonate
summary: "With yes, reflected damage goes off at the attacker as a warhead burst; with no, the attacker takes it directly."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "no"
---

A burst uses the rules' `Invisible` projectile, so the warhead's animation and splash damage show, and it can hurt objects near the attacker. Without an `Invisible` projectile the burst deals its blast damage only. See [Reflected damage](/systems/attached-effect-types/#reflected-damage).
