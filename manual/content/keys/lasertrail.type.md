---
key: LaserTrail.Type
summary: "A laser trail type the object draws from its centre while it holds the effect."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

Name a type from the art's `[LaserTrailTypes]`; a name it does not list is left out. The trail shows from the moment the effect is attached until it is removed, also while the effect waits on a delay or is off line, and follows the [laser trail](/systems/laser-trails/) type's cloak and colour keys. Each instance draws its own trail, so a cumulative effect draws one for each instance.
