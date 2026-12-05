---
key: AffectsTarget
summary: "The kinds of object the effect can be attached to."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "all"
---

Takes the Phobos target names `infantry`, `units`, `buildings`, `aircraft`, `all` and `none`, which can be combined with commas. Aircraft are judged as `aircraft`, and a one-cell structure that undeploys into a vehicle as `units`. See [Attaching](/systems/attached-effect-types/#attaching).
