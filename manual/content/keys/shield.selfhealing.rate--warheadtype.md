---
key: Shield.SelfHealing.Rate
scope: warheadtype
summary: "Game minutes between self-healing steps while the override is in force."
see_also: ["system:shields"]
when_omitted:
  kind: inherited
  note: "The shield type’s SelfHealing.Rate."
---

A negative value keeps the type's rate. A running wait keeps its share at the new rate. See [Warhead overrides](/systems/shields/#warhead-overrides).
