---
key: ForceWeapon.Disguised
scope: aircrafttype
summary: "The weapon the object uses against a disguised object, such as a spy or a mirage tank."
see_also: ["system:forced-weapons"]
when_omitted:
  kind: value
  value: "-1"
---

A soldier or vehicle that wears a disguise counts, and so does a unit with a `MirageType`. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. See [Target states](/systems/forced-weapons/#target-states).
