---
key: InheritArmor.Allowed
scope: shieldtype
summary: "The object types whose armor an InheritArmorFromTechno shield takes; empty for every type."
see_also: ["system:shields", "InheritArmorFromTechno"]
when_omitted:
  kind: value
  value: "none"
---

With [`InheritArmorFromTechno=yes`](/keys/inheritarmorfromtechno/), a shield takes the armor of an object whose type this list names, or of any object when the list is empty; [`InheritArmor.Disallowed`](/keys/inheritarmor.disallowed/) still leaves types out. On any other object the shield keeps its own [`Armor`](/keys/armor/#scope-shieldtype).
