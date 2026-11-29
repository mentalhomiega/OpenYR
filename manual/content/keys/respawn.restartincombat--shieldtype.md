---
key: Respawn.RestartInCombat
scope: shieldtype
summary: "With yes, a hit on the object starts a broken shield's wait to come back again."
see_also: ["system:shields", "Respawn.RestartInCombatDelay"]
when_omitted:
  kind: value
  value: "yes"
---

While the shield is broken, a damaging hit on the object starts the [`Respawn.Rate`](/keys/respawn.rate/) wait again from the beginning, or, with [`Respawn.RestartInCombatDelay`](/keys/respawn.restartincombatdelay/), holds it back for that many frames. With `no`, hits do not change the wait. [Recovering](/systems/shields/#recovering) lists the hits that count.
