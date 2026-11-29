---
key: Respawn.Rate
scope: shieldtype
summary: "The game minutes a broken shield takes to come back."
see_also: ["system:shields", "Respawn"]
when_omitted:
  kind: value
  value: "0.0"
---

A broken shield with a [`Respawn`](/keys/respawn/) amount comes back this many game minutes, of 900 frames each, after it broke; `0.5` is 450 frames, and 0 brings it back at once. A hit can start the wait again under [`Respawn.RestartInCombat`](/keys/respawn.restartincombat/). See [Recovering](/systems/shields/#recovering).
