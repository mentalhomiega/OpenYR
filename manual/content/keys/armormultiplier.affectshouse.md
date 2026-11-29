---
key: ArmorMultiplier.AffectsHouse
summary: "Whose hits the effect's ArmorMultiplier applies to, judged from the attacking house toward the object's owner."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "all"
---

Takes the Phobos house names: `owner` or `self`, `allies` or `ally`, `enemies` or `enemy`, `neutral`, `team`, `others`, `all` and `none`, which can be combined with commas. A hit without an attacking house passes. See [Limited armor multipliers](/systems/attached-effect-types/#limited-armor-multipliers).
