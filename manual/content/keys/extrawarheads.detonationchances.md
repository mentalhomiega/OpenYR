---
key: ExtraWarheads.DetonationChances
summary: "The chance that each of this weapon's ExtraWarheads goes off, in the same order."
see_also: [ExtraWarheads, ExtraWarheads.RollChances]
when_omitted:
  kind: value
  value: "every warhead always goes off"
---

`ExtraWarheads.DetonationChances` is a Phobos key: a comma-separated list of chances, one for each entry of [`ExtraWarheads`](/keys/extrawarheads/), written as `50%` or `0.5`. A warhead beyond the end of the list takes the last chance. The chance is drawn each time the warhead would go off, and also applies to a warhead that a roll of [`ExtraWarheads.RollChances`](/keys/extrawarheads.rollchances/) picked.
