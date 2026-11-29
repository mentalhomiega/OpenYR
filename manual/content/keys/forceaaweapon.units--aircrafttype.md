---
key: ForceAAWeapon.Units
scope: aircrafttype
summary: "The weapon the object uses against a vehicle in the air."
see_also: ["system:forced-weapons"]
when_omitted:
  kind: value
  value: "-1"
---

It replaces [`ForceWeapon.Units`](/keys/forceweapon.units/) and [`ForceWeapon.Naval.Units`](/keys/forceweapon.naval.units/) against a vehicle in the air, such as a jumpjet vehicle in flight. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target kinds](/systems/forced-weapons/#target-kinds).
