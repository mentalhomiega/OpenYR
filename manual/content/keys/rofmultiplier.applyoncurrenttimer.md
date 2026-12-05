---
key: ROFMultiplier.ApplyOnCurrentTimer
summary: "Whether the ROFMultiplier also changes a reload in progress when the effect starts working."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "yes"
---

It applies when the effect is attached, or when its `AttachEffect.InitialDelays` wait ends, and only with a `ROFMultiplier` above 0. See [What an effect does](/systems/attached-effect-types/#what-an-effect-does).
