---
key: Armor
scope: shieldtype
label: Shield armor class
see_also: ["system:shields", "InheritArmorFromTechno"]
when_omitted:
  kind: value
  value: "none"
---

The armor class of an active shield. Hits on the shield use the warhead's `Verses` against it, and attackers judge their weapons against it instead of the object's own armor. [`InheritArmorFromTechno=yes`](/keys/inheritarmorfromtechno/) gives the shield the object's armor instead. See [Targeting](/systems/shields/#targeting).
