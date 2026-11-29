---
key: AttachEffect.InitialDelays
scope: aircrafttype
summary: "Frames each of the type's own attached effects waits before it first works."
see_also: ["system:attached-effect-types", "AttachEffect.Delays"]
when_omitted:
  kind: value
  value: "0"
---

The wait counts from the object's first frame in play, and does not count while the object is inside a transport or building. Entries match `AttachEffect.AttachTypes` in order, and an effect past the end of the list takes the last entry. See [Duration](/systems/attached-effect-types/#duration).
