---
key: ArmorMultiplier
summary: "A divisor for the damage the object takes while the effect works."
see_also: ["system:attached-effect-types", "ArmorMultiplier.AllowWarheads", "ArmorMultiplier.Chance"]
when_omitted:
  kind: value
  value: "1"
---

It multiplies with the other effects' armor multipliers; a product of 0 or below leaves the object unhurt by unforced hits. With the `ArmorMultiplier.*` limits it is judged hit by hit. See [What an effect does](/systems/attached-effect-types/#what-an-effect-does) and [Limited armor multipliers](/systems/attached-effect-types/#limited-armor-multipliers).
