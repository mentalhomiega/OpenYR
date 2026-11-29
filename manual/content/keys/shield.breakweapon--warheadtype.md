---
key: Shield.BreakWeapon
scope: warheadtype
summary: "A weapon set off at the object when this warhead breaks its shield."
see_also: ["system:shields", "BreakWeapon"]
when_omitted:
  kind: inherited
  note: "The shield type's BreakWeapon."
---

When this warhead breaks a shield, by damage or by [`Shield.Break`](/keys/shield.break/), this weapon goes off at the object instead of the shield type's [`BreakWeapon`](/keys/breakweapon/). See [Breaking](/systems/shields/#breaking).
