---
key: Crit.AffectsTarget
summary: "The kinds of object, and the ground under them, that the warhead's critical hits can land on."
see_also: ["system:critical-hits", "Crit.AffectsHouse"]
when_omitted:
  kind: value
  value: "all"
---

Takes the Phobos target names `infantry`, `units`, `buildings`, `land`, `water`, `all` and `none`, which can be combined with commas. An object passes only when its kind is listed, and aircraft count as `units`. When the list names `land` or `water`, the ground under the object must match too. See [Which objects can be hit](/systems/critical-hits/#which-objects-can-be-hit).
