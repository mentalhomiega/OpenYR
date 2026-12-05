---
key: ForceAAWeapon.InRange
scope: aircrafttype
summary: "Weapon numbers the object uses against a target in the air within the matching distances."
see_also: ["system:forced-weapons", "ForceAAWeapon.InRange.Overrides"]
when_omitted:
  kind: value
  value: "none"
---

Against a target in the air, this list replaces [`ForceWeapon.InRange`](/keys/forceweapon.inrange/) when it has entries, with [`ForceAAWeapon.InRange.Overrides`](/keys/forceaaweapon.inrange.overrides/) as its distances. When it is empty, a target in the air is tested with `ForceWeapon.InRange`. See [Distance lists](/systems/forced-weapons/#distance-lists).
