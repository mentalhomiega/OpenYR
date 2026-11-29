---
key: SelfHealing.RestartInCombatDelay
scope: shieldtype
summary: "Frames after the last hit before the shield heals again."
see_also: ["system:shields", "SelfHealing.RestartInCombat"]
when_omitted:
  kind: value
  value: "0"
---

With [`SelfHealing.RestartInCombat=yes`](/keys/selfhealing.restartincombat/) and a delay above 0, a hit stops the shield's self-healing, and the full [`SelfHealing.Rate`](/keys/selfhealing.rate/#scope-shieldtype) wait starts once this many frames pass with no further hit. At 0, a hit starts the wait again at once. See [Recovering](/systems/shields/#recovering).
