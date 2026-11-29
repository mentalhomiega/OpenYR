---
key: Crit.AffectsAbovePercent
summary: "The share of health, from 0 to 1, an object must be above for the warhead's critical hits to land on it."
see_also: ["system:critical-hits", "Crit.AffectsBelowPercent"]
when_omitted:
  kind: value
  value: "0"
---

Write it as `50%` or `0.5`. An object at exactly this share cannot be hit; an object with no strength left passes when this is 0 or less. See [Which objects can be hit](/systems/critical-hits/#which-objects-can-be-hit).
