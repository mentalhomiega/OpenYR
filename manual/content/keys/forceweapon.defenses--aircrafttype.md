---
key: ForceWeapon.Defenses
scope: aircrafttype
summary: "The weapon the object uses against a defensive structure."
see_also: ["system:forced-weapons", "ForceWeapon.Buildings"]
when_omitted:
  kind: value
  value: "-1"
---

A defensive structure is one with `BuildCat=Combat`. Against other structures [`ForceWeapon.Buildings`](/keys/forceweapon.buildings/) applies. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target kinds](/systems/forced-weapons/#target-kinds).
