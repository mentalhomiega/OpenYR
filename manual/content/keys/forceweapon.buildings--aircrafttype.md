---
key: ForceWeapon.Buildings
scope: aircrafttype
summary: "The weapon the object uses against a structure."
see_also: ["system:forced-weapons", "ForceWeapon.Defenses"]
when_omitted:
  kind: value
  value: "-1"
---

[`ForceWeapon.Defenses`](/keys/forceweapon.defenses/) replaces it against a `BuildCat=Combat` structure when set. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target kinds](/systems/forced-weapons/#target-kinds).
