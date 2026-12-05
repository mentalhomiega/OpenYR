---
key: CumulativeAnimations.CountIncrement
scope: attacheffecttype
summary: "The number of active instances that moves a cumulative animation on to the next in the list."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "1"
---

The animation for a count is the entry at (count - 1) divided by this value, rounded down; the last entry serves beyond the list. A value below 1 counts as 1. See [Animation](/systems/attached-effect-types/#animation).
