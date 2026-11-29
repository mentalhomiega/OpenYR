---
key: Crit.Warhead
summary: "A warhead a critical hit sets off on each object it lands on, in place of plain extra damage."
see_also: ["system:critical-hits", "Crit.Warhead.FullDetonation"]
when_omitted:
  kind: value
  value: "none"
---

The warhead goes off at the object's centre with [`Crit.ExtraDamage`](/keys/crit.extradamage/) as its damage, aimed at the object, and its `CellSpread` can reach other objects. It is a full detonation, with its animation, light, debris and its own critical hits, unless [`Crit.Warhead.FullDetonation=no`](/keys/crit.warhead.fulldetonation/). A chain of `Crit.Warhead` values that leads back to a warhead whose critical hits are being dealt stops there. See [The extra damage](/systems/critical-hits/#the-extra-damage).
