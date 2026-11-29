---
key: Culling.RookieChance
summary: "The percent chance that a rookie firer's Culling warhead culls a weak victim."
see_also: [Culling, "Culling.Chance"]
when_omitted:
  kind: inherited
  note: "Culling.Chance."
---

`Culling.RookieChance` is rolled on every hit by a [`Culling=yes`](/keys/culling/) warhead whose firer is a rookie and whose victim is weak enough. `100` or more always culls and `0` or less never does. [Thresholds and chances](/keys/culling/#thresholds-and-chances) gives the details. An Ares key.
