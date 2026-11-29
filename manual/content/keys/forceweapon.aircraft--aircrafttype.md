---
key: ForceWeapon.Aircraft
scope: aircrafttype
summary: "The weapon the object uses against an aircraft."
see_also: ["system:forced-weapons", "ForceAAWeapon.Aircraft"]
when_omitted:
  kind: value
  value: "-1"
---

Against an aircraft in the air, [`ForceAAWeapon.Aircraft`](/keys/forceaaweapon.aircraft/) replaces it when set, so with both set this key covers landed aircraft. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target kinds](/systems/forced-weapons/#target-kinds).
