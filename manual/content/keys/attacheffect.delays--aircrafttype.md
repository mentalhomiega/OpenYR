---
key: AttachEffect.Delays
scope: aircrafttype
summary: "Frames each of the type's own attached effects waits after running out before it starts again."
see_also: ["system:attached-effect-types", "AttachEffect.InitialDelays"]
when_omitted:
  kind: value
  value: "0"
---

While it waits, the effect does nothing and shows no animation. 0 restarts it at once, and -1 ends it for good, which fires its `ExpireWeapon` for `expire`. Entries match `AttachEffect.AttachTypes` in order, and an effect past the end of the list takes the last entry. See [Duration](/systems/attached-effect-types/#duration).
