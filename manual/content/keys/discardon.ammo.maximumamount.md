---
key: DiscardOn.Ammo.MaximumAmount
summary: "The most ammunition at which DiscardOn=ammo ends the effect."
see_also: ["system:attached-effect-types", "DiscardOn.Ammo.MinimumAmount"]
when_omitted:
  kind: value
  value: "-1"
---

-1 leaves the upper bound open. With both bounds open, `DiscardOn=ammo` ends the effect at once. See [Discard conditions](/systems/attached-effect-types/#discard-conditions).
