---
key: Respawn.RestartInCombatDelay
scope: shieldtype
summary: "Frames after the last hit before a broken shield's wait to come back starts again."
see_also: ["system:shields", "Respawn.RestartInCombat"]
when_omitted:
  kind: value
  value: "0"
---

With [`Respawn.RestartInCombat=yes`](/keys/respawn.restartincombat/) and a delay above 0, a hit stops the respawn wait, and the full [`Respawn.Rate`](/keys/respawn.rate/) wait starts once this many frames pass with no further hit. At 0, a hit starts the wait again at once. See [Recovering](/systems/shields/#recovering).
