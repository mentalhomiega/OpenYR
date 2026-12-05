---
key: SelfHealing.RestartInCombat
scope: shieldtype
summary: "With yes, a hit on the object starts the shield's next self-healing step's wait again."
see_also: ["system:shields", "SelfHealing.RestartInCombatDelay"]
when_omitted:
  kind: value
  value: "yes"
---

While the shield is up, a damaging hit on the object starts the [`SelfHealing.Rate`](/keys/selfhealing.rate/#scope-shieldtype) wait again from the beginning, or, with [`SelfHealing.RestartInCombatDelay`](/keys/selfhealing.restartincombatdelay/), stops self-healing for that many frames. With `no`, hits do not change the wait. [Recovering](/systems/shields/#recovering) lists the hits that count.
