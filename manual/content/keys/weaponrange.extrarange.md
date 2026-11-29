---
key: WeaponRange.ExtraRange
summary: "Cells added to the range of the object's weapons while the effect works."
see_also: ["system:attached-effect-types", "WeaponRange.Multiplier"]
when_omitted:
  kind: value
  value: "0"
---

The values of the working effects are summed and added after every `WeaponRange.Multiplier`; a negative sum shortens the range, never below 0. See [What an effect does](/systems/attached-effect-types/#what-an-effect-does).
