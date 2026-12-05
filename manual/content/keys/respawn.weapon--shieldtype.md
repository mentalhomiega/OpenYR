---
key: Respawn.Weapon
scope: shieldtype
summary: "A weapon set off at the object when its shield comes back."
see_also: ["system:shields", "Respawn.Anim", "BreakWeapon"]
when_omitted:
  kind: value
  value: "none"
---

When a broken shield comes back, this weapon goes off at the object's centre with the object as the firer and the weapon's own `Damage`, as a death weapon does. Give it a projectile, or it does nothing. See [Recovering](/systems/shields/#recovering).
