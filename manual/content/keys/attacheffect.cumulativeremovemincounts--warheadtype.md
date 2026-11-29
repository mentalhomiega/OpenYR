---
key: AttachEffect.CumulativeRemoveMinCounts
scope: warheadtype
summary: "For each removed cumulative type, the fewest working instances there must be for the warhead to remove any."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

Entries match the removed types in order, and a type past the end of the list takes the last entry. 0 or less sets no minimum. See [Removing](/systems/attached-effect-types/#removing).
