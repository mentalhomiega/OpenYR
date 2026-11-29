---
key: Crit.Warhead.FullDetonation
summary: "With no, the Crit.Warhead deals its blast damage only."
see_also: ["system:critical-hits"]
when_omitted:
  kind: value
  value: "yes"
---

A [`Crit.Warhead`](/keys/crit.warhead/) normally goes off as a projectile burst would, with its animation, light, debris and critical hits. With `no` it only deals its damage to the objects in its `CellSpread`. The rules must have an `Invisible` projectile for a full detonation; without one the warhead deals its blast damage only. See [The extra damage](/systems/critical-hits/#the-extra-damage).
