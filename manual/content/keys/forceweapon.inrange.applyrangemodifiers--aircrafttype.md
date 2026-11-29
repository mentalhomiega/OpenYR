---
key: ForceWeapon.InRange.ApplyRangeModifiers
scope: aircrafttype
summary: "With yes, the ForceWeapon.InRange distances include the firer's attached effect range changes, and an entry without an override uses its weapon's range."
see_also: ["system:forced-weapons"]
when_omitted:
  kind: inherited
  note: "[General] ForceWeapon.InRange.ApplyRangeModifiers, which is no by default."
---

With `yes`, each distance of [`ForceWeapon.InRange`](/keys/forceweapon.inrange/) is changed by the [`WeaponRange.Multiplier`](/keys/weaponrange.multiplier/) and [`WeaponRange.ExtraRange`](/keys/weaponrange.extrarange/) of the firer's attached effects that apply to that entry's weapon, and an entry without an override starts from that weapon's `Range`. An entry of -1 uses the weapon of the usual choice. See [Distance lists](/systems/forced-weapons/#distance-lists).
