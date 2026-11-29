---
key: AttachEffect.ReplaceLongerDuration
scope: warheadtype
summary: "With yes, attaching an effect again restarts it even when it has more time left than the new duration."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: inherited
  note: "[General] AttachEffect.ReplaceLongerDuration, which is no by default."
---

Without it, an instance restarts only when the new duration is at least the time it has left. See [Attaching](/systems/attached-effect-types/#attaching).
