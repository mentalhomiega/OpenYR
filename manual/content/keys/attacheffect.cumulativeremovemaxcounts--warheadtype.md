---
key: AttachEffect.CumulativeRemoveMaxCounts
scope: warheadtype
summary: "For each removed cumulative type, the most instances the warhead removes."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

Entries match the removed types in order, and a type past the end of the list takes the last entry. 0 or less removes every instance. See [Removing](/systems/attached-effect-types/#removing).
