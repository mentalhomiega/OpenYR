---
key: AttachEffect.DurationOverrides
scope: aircrafttype
summary: "Durations that replace the Duration of the type's own attached effects, one for each."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

A value of 0 keeps the effect type's [`Duration`](/keys/duration/#scope-attacheffecttype). Entries match `AttachEffect.AttachTypes` in order, and an effect past the end of the list takes the last entry. See [Duration](/systems/attached-effect-types/#duration).
