---
key: ForceAAWeapon.Aircraft
scope: aircrafttype
summary: "The weapon the object uses against an aircraft in the air."
see_also: ["system:forced-weapons"]
when_omitted:
  kind: value
  value: "-1"
---

It replaces [`ForceWeapon.Aircraft`](/keys/forceweapon.aircraft/) against an aircraft in the air. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target kinds](/systems/forced-weapons/#target-kinds).
