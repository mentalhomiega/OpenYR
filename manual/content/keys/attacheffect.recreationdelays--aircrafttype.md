---
key: AttachEffect.RecreationDelays
scope: aircrafttype
summary: "Frames after which each of the type's own attached effects comes back once it is discarded or removed."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "-1"
---

With 0 or more, a discarded or removed effect stays on the object, does nothing for that many frames and then starts again. With -1 it is gone for good. Entries match `AttachEffect.AttachTypes` in order, and an effect past the end of the list takes the last entry. See [Ending](/systems/attached-effect-types/#ending).
