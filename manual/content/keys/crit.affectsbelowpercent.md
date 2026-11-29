---
key: Crit.AffectsBelowPercent
summary: "The highest share of health, from 0 to 1, an object can have for the warhead's critical hits to land on it."
see_also: ["system:critical-hits", "Crit.AffectsAbovePercent"]
when_omitted:
  kind: value
  value: "1"
---

Write it as `50%` or `0.5`. An object at exactly this share can still be hit. An object with no strength left passes when `Crit.AffectsAbovePercent` is 0 or less. Critical hits come before the burst's own damage, so the object's health before the burst decides. See [Which objects can be hit](/systems/critical-hits/#which-objects-can-be-hit).
