---
key: InitialStrength
scope: shieldtype
summary: "The strength a shield of this type starts with."
see_also: ["system:shields"]
when_omitted:
  kind: inherited
  note: "The shield type's full Strength."
---

A new object's shield starts at `InitialStrength` instead of its full [`Strength`](/keys/strength/#scope-shieldtype), and heals or respawns from there as usual. A negative value starts it full. See [Shield types](/systems/shields/#shield-types).
