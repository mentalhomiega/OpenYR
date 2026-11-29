---
key: Crit.AffectsHouse
summary: "Whose objects the warhead's critical hits can land on, judged from the house that fired the projectile."
see_also: ["system:critical-hits", "Crit.AffectsTarget"]
when_omitted:
  kind: value
  value: "all"
---

Takes the Phobos house names: `owner` or `self`, `allies` or `ally`, `enemies` or `enemy`, `neutral`, `team`, `others`, `all` and `none`, which can be combined with commas. A projectile without a firing house skips this test. See [Which objects can be hit](/systems/critical-hits/#which-objects-can-be-hit).
