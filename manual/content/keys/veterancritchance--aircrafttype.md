---
key: VeteranCritChance
scope: aircrafttype
summary: "The multiplier on the critical hit chance of this object's warheads once it has the CRITCHANCE ability."
see_also: ["system:critical-hits"]
when_omitted:
  kind: inherited
  note: "[General] VeteranCritChance, which is 1 by default."
---

`VeteranCritChance` is a Phobos key. When the object has `CRITCHANCE` in its [veteran or elite abilities](/systems/veterancy/), the [`Crit.Chance`](/keys/crit.chance/) of the warheads it fires is multiplied by this value. Above 1 raises the chance, below 1 lowers it, and a negative value makes it 0. See [The chance](/systems/critical-hits/#the-chance).
