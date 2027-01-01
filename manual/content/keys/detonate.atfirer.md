---
key: Detonate.AtFirer
summary: "Whether the detonation happens at the structure that fires the superweapon."
see_also: [Detonate.Warhead, Detonate.Weapon]
when_omitted:
  kind: value
  value: "no, so it happens at the target cell"
---

`Detonate.AtFirer` is a Phobos key. The structure is the first powered one of the house that grants the weapon and has the target inside [`SW.RangeMinimum`](/keys/sw.rangeminimum/) and [`SW.RangeMaximum`](/keys/sw.rangemaximum/). Without such a structure nothing goes off.
