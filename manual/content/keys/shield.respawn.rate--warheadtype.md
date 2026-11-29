---
key: Shield.Respawn.Rate
scope: warheadtype
summary: "Game minutes a broken shield waits to return while the override is in force."
see_also: ["system:shields"]
when_omitted:
  kind: inherited
  note: "The shield type’s Respawn.Rate."
---

A negative value keeps the type's rate. A running respawn wait keeps its share at the new rate, unless `Shield.Respawn.RestartTimer` restarts it. When the override ends, the wait that remains is scaled back to the type's rate the same way. See [Warhead overrides](/systems/shields/#warhead-overrides).
