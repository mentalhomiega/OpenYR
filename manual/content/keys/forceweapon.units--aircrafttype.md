---
key: ForceWeapon.Units
scope: aircrafttype
summary: "The weapon the object uses against a vehicle."
see_also: ["system:forced-weapons", "ForceWeapon.Naval.Units", "ForceAAWeapon.Units"]
when_omitted:
  kind: value
  value: "-1"
---

[`ForceWeapon.Naval.Units`](/keys/forceweapon.naval.units/) replaces it against a naval vehicle, and [`ForceAAWeapon.Units`](/keys/forceaaweapon.units/) against a vehicle in the air, when set. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target kinds](/systems/forced-weapons/#target-kinds).
