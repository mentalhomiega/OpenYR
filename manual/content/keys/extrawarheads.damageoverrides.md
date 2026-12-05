---
key: ExtraWarheads.DamageOverrides
summary: "The damage each of this weapon's ExtraWarheads deals, in the same order."
see_also: [ExtraWarheads]
when_omitted:
  kind: value
  value: "the weapon's Damage for every warhead"
---

`ExtraWarheads.DamageOverrides` is a Phobos key: a comma-separated list of whole numbers, one for each entry of [`ExtraWarheads`](/keys/extrawarheads/). A warhead beyond the end of the list takes the last number.
