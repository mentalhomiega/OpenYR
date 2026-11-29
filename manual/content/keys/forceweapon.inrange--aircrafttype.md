---
key: ForceWeapon.InRange
scope: aircrafttype
summary: "Weapon numbers the object uses against a target within the matching distances."
see_also: ["system:forced-weapons", "ForceWeapon.InRange.Overrides", "ForceAAWeapon.InRange"]
when_omitted:
  kind: value
  value: "none"
---

Each entry pairs with the entry at the same place in [`ForceWeapon.InRange.Overrides`](/keys/forceweapon.inrange.overrides/), and the first entry whose distance reaches the target decides. An entry of -1 keeps the usual choice. Without overrides or [`ForceWeapon.InRange.ApplyRangeModifiers=yes`](/keys/forceweapon.inrange.applyrangemodifiers/#scope-aircrafttype), every entry's distance is 0, so the list does nothing. See [Distance lists](/systems/forced-weapons/#distance-lists).
