---
key: AttachEffect.CumulativeSourceMaxCount
scope: warheadtype
summary: "The most instances of a cumulative effect the object can hold from this warhead and the same firer."
see_also: ["system:attached-effect-types", "Cumulative.MaxCount"]
when_omitted:
  kind: value
  value: "-1"
---

At the limit the warhead restarts an instance instead of adding one. -1 sets no limit. See [Attaching](/systems/attached-effect-types/#attaching).
