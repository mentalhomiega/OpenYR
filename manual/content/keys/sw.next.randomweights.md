---
key: SW.Next.RandomWeights
summary: "The weight of each superweapon of SW.Next when a roll picks one."
see_also: [SW.Next, SW.Next.RollChances]
when_omitted:
  kind: value
  value: "every listed weapon fires"
---

`SW.Next.RandomWeights` is a Phobos key. Each roll fires one weapon, picked by these weights. `SW.Next.RandomWeights0`, `SW.Next.RandomWeights1` and so on give each roll its own weights, and a roll without any uses those of roll 0. [`SW.Next.RollChances`](/keys/sw.next.rollchances/) sets how many rolls there are; without it there is one.
