---
key: DiscardOn.Health.AbovePercent
summary: "The share of health, from 0 to 1, an object must be above for DiscardOn=health to end the effect."
see_also: ["system:attached-effect-types", "DiscardOn.Health.BelowPercent"]
when_omitted:
  kind: value
  value: "-1"
---

Write it as `50%` or `0.5`. An object at exactly this share does not pass. An object with no strength left passes when this is 0 or less. See [Discard conditions](/systems/attached-effect-types/#discard-conditions).
