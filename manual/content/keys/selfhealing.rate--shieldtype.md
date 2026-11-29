---
key: SelfHealing.Rate
scope: shieldtype
label: Shield self-healing interval
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "0.0"
---

The game minutes, of 900 frames each, between a shield's [`SelfHealing`](/keys/selfhealing/#scope-shieldtype) steps; 0 heals it at once. A hit can start the wait again under [`SelfHealing.RestartInCombat`](/keys/selfhealing.restartincombat/). See [Recovering](/systems/shields/#recovering).
