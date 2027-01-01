---
key: LimboDelivery.RandomWeights
summary: "The weight of each structure of LimboDelivery.Types when a roll picks one."
see_also: [LimboDelivery.Types, LimboDelivery.RollChances]
when_omitted:
  kind: value
  value: "every listed structure is delivered"
---

`LimboDelivery.RandomWeights` is a Phobos key. Each roll delivers one structure, picked by these weights. `LimboDelivery.RandomWeights0`, `LimboDelivery.RandomWeights1` and so on give each roll its own weights, and a roll without any uses those of roll 0. [`LimboDelivery.RollChances`](/keys/limbodelivery.rollchances/) sets how many rolls there are; without it there is one.
