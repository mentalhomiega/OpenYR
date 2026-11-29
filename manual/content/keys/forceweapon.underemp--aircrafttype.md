---
key: ForceWeapon.UnderEMP
scope: aircrafttype
summary: "The weapon the object uses against an object that an EMP has disabled."
see_also: ["system:forced-weapons"]
when_omitted:
  kind: value
  value: "-1"
---

The target counts while its EMP stun lasts. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target states](/systems/forced-weapons/#target-states).
