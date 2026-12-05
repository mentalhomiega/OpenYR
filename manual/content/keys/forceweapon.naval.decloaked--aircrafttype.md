---
key: ForceWeapon.Naval.Decloaked
scope: aircrafttype
summary: "The weapon the object uses against a naval object that can cloak and is uncloaked at the moment."
see_also: ["system:forced-weapons", "ForceWeapon.Cloaked"]
when_omitted:
  kind: value
  value: "-1"
---

The target's type must be both `Cloakable=yes` and `Naval=yes`, and the target must be fully uncloaked. The value is a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1 forces nothing, and a number with no weapon slot is ignored. This test comes first. See [Target states](/systems/forced-weapons/#target-states).
