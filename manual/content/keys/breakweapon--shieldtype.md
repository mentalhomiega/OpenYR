---
key: BreakWeapon
scope: shieldtype
summary: "A weapon set off at the object when its shield breaks."
see_also: ["system:shields", "BreakAnim", "Shield.BreakWeapon"]
when_omitted:
  kind: value
  value: "none"
---

When the shield breaks, this weapon goes off at the object's centre with the object as the firer and the weapon's own `Damage`, unless the warhead that broke it has its own [`Shield.BreakWeapon`](/keys/shield.breakweapon/). Its warhead hits the object too, which no longer has a shield up. See [Breaking](/systems/shields/#breaking).
