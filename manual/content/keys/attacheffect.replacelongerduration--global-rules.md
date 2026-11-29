---
key: AttachEffect.ReplaceLongerDuration
scope: global-rules
summary: "Whether attaching an effect again restarts it even when it has more time left, for weapons and warheads that do not say."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "no"
---

This Phobos key in `[General]` is the value [`AttachEffect.ReplaceLongerDuration`](/keys/attacheffect.replacelongerduration/#scope-warheadtype) takes on a warhead or weapon that does not set it. An object type's own effects never use it.
