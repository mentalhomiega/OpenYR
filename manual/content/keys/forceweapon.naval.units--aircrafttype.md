---
key: ForceWeapon.Naval.Units
scope: aircrafttype
summary: "The weapon the object uses against a naval vehicle."
see_also: ["system:forced-weapons", "ForceWeapon.Units"]
when_omitted:
  kind: value
  value: "-1"
---

A naval vehicle is one whose type is `Naval=yes`. It replaces [`ForceWeapon.Units`](/keys/forceweapon.units/) against such a vehicle when set. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target kinds](/systems/forced-weapons/#target-kinds).
