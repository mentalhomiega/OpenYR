---
key: Shield.Respawn.Amount
scope: warheadtype
summary: "The strength a broken shield returns with while the override is in force."
see_also: ["system:shields"]
when_omitted:
  kind: inherited
  note: "The shield type’s Respawn."
---

Read as `Respawn` is: a share of `Strength` from -1 to 1, otherwise hit points. A value of 0 or less keeps the type's. A type without `Respawn` respawns while the override lasts. See [Warhead overrides](/systems/shields/#warhead-overrides).
