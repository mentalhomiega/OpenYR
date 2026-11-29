---
key: ForceAAWeapon.InRange.Overrides
scope: aircrafttype
summary: "The distances, in cells, at which each ForceAAWeapon.InRange entry applies."
see_also: ["system:forced-weapons"]
when_omitted:
  kind: value
  value: "none"
---

The entry at each place sets the distance for the [`ForceAAWeapon.InRange`](/keys/forceaaweapon.inrange/) entry at the same place. A missing entry, 0 or a negative value gives the weapon's own `Range` with [`ForceAAWeapon.InRange.ApplyRangeModifiers=yes`](/keys/forceaaweapon.inrange.applyrangemodifiers/#scope-aircrafttype), and 0 otherwise. See [Distance lists](/systems/forced-weapons/#distance-lists).
