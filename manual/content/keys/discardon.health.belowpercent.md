---
key: DiscardOn.Health.BelowPercent
summary: "The highest share of health, from 0 to 1, at which DiscardOn=health ends the effect."
see_also: ["system:attached-effect-types", "DiscardOn.Health.AbovePercent"]
when_omitted:
  kind: value
  value: "-1"
---

Write it as `50%` or `0.5`. An object at exactly this share passes. Set it, since the default of -1 never passes. See [Discard conditions](/systems/attached-effect-types/#discard-conditions).
