---
key: SW.Link.RandomWeights
summary: "The weight of each superweapon of SW.Link when a roll picks one."
see_also: [SW.Link, SW.Link.RollChances]
when_omitted:
  kind: value
  value: "every listed weapon is used"
---

`SW.Link.RandomWeights` is a Phobos key. Each roll picks one weapon by these weights. `SW.Link.RandomWeights0`, `SW.Link.RandomWeights1` and so on give each roll its own weights, and a roll without any uses those of roll 0. [`SW.Link.RollChances`](/keys/sw.link.rollchances/) sets how many rolls there are; without it there is one.
