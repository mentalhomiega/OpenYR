---
key: Splits.UseWeaponTargeting
scope: bullettype
summary: "With yes, only objects the AirburstWeapon could target are candidates for a split's bomblets."
see_also: ["system:projectile-flight"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Splits.UseWeaponTargeting, which is no by default."
---

With `yes`, a candidate must be a `LegalTarget=yes` object whose armor the weapon's warhead harms, and not in the air unless the weapon's projectile is `AA=yes`. The weapon's [`CanTarget`](/keys/cantarget/#scope-weapontype), [`CanTargetHouses`](/keys/cantargethouses/#scope-weapontype) and attached effect requirements must also allow it, which is not tested when the firer is gone. See [Phobos cluster keys](/systems/projectile-flight/#phobos-cluster-keys).
