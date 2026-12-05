---
key: ForceWeapon.Infantry
scope: aircrafttype
summary: "The weapon the object uses against a soldier."
see_also: ["system:forced-weapons", "ForceAAWeapon.Infantry"]
when_omitted:
  kind: value
  value: "-1"
---

Against a soldier in the air, [`ForceAAWeapon.Infantry`](/keys/forceaaweapon.infantry/) replaces it when set. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target kinds](/systems/forced-weapons/#target-kinds).
