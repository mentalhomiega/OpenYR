---
key: ExtraWarheads.RandomWeights
summary: "The weights by which a roll of ExtraWarheads.RollChances picks one of this weapon's ExtraWarheads."
see_also: [ExtraWarheads.RollChances, ExtraWarheads]
when_omitted:
  kind: value
  value: "none"
---

`ExtraWarheads.RandomWeights` is a Phobos key: a comma-separated list of whole numbers, one for each entry of [`ExtraWarheads`](/keys/extrawarheads/). The first roll of [`ExtraWarheads.RollChances`](/keys/extrawarheads.rollchances/) picks a warhead with a chance in proportion to its weight; a weight of 0 or below never picks it.

The weights of each roll can also be set apart: `ExtraWarheads.RandomWeights0` for the first roll, `ExtraWarheads.RandomWeights1` for the second, and so on. `ExtraWarheads.RandomWeights` replaces `ExtraWarheads.RandomWeights0` when both are set. The numbered keys are read until one is missing, and a roll past the last list read uses that last list.
