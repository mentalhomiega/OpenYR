---
key: AttachEffect.CumulativeRefreshAll
scope: warheadtype
summary: "With yes, a cumulative effect at its limit restarts every matching instance."
see_also: ["system:attached-effect-types", "AttachEffect.CumulativeRefreshAll.OnAttach", "AttachEffect.CumulativeRefreshSameSourceOnly"]
when_omitted:
  kind: value
  value: "no"
---

Without it, the warhead restarts only the matching instance with the least time left, and only when its new duration is at least that long. With `yes` every matching instance restarts, whatever time it has left. See [Attaching](/systems/attached-effect-types/#attaching).
