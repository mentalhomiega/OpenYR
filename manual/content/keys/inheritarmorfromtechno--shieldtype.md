---
key: InheritArmorFromTechno
scope: shieldtype
summary: "With yes, the shield has its object's own armor instead of its type's Armor."
see_also: ["system:shields", "InheritArmor.Allowed", "InheritArmor.Disallowed"]
when_omitted:
  kind: value
  value: "no"
---

With `InheritArmorFromTechno=yes`, an active shield counts as the armor of the object it is on, for damage and for targeting, in place of its type's [`Armor`](/keys/armor/#scope-shieldtype). [`InheritArmor.Allowed`](/keys/inheritarmor.allowed/) and [`InheritArmor.Disallowed`](/keys/inheritarmor.disallowed/) limit it to some object types. See [Targeting](/systems/shields/#targeting).
