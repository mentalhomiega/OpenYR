---
key: DiscardOn.OwnerChange.ComputerToHuman
summary: "Whether DiscardOn=ownerchange ends the effect when a computer player's object passes to a human player."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "yes"
---

With both this and [`DiscardOn.OwnerChange.HumanToComputer`](/keys/discardon.ownerchange.humantocomputer/) on, any change of owner ends the effect. With only one on, only a change in that direction does; with neither, none does. See [Discard conditions](/systems/attached-effect-types/#discard-conditions).
