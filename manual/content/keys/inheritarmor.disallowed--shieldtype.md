---
key: InheritArmor.Disallowed
scope: shieldtype
summary: "The object types whose armor an InheritArmorFromTechno shield never takes."
see_also: ["system:shields", "InheritArmorFromTechno"]
when_omitted:
  kind: value
  value: "none"
---

With [`InheritArmorFromTechno=yes`](/keys/inheritarmorfromtechno/), a shield on an object whose type this list names keeps its own [`Armor`](/keys/armor/#scope-shieldtype), even when [`InheritArmor.Allowed`](/keys/inheritarmor.allowed/) lists the type.
