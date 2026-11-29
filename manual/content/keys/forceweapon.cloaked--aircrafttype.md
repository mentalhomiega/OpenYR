---
key: ForceWeapon.Cloaked
scope: aircrafttype
summary: "The weapon the object uses against a fully cloaked object."
see_also: ["system:forced-weapons", "ForceWeapon.Naval.Decloaked"]
when_omitted:
  kind: value
  value: "-1"
---

An object that is still cloaking or uncloaking does not count. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target states](/systems/forced-weapons/#target-states).
