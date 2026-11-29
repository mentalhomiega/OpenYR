---
key: Shield.Respawn.Duration
scope: warheadtype
summary: "Frames for which the warhead’s respawn keys replace the shield type’s."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "0"
---

Each hit that carries the keys starts the duration again. With `0` the warhead changes nothing about respawning, unless [`Shield.Respawn.RestartTimer`](/keys/shield.respawn.restarttimer/) is set. Which shield types are affected follows [`Shield.Respawn.Types`](/keys/shield.respawn.types/). See [Warhead overrides](/systems/shields/#warhead-overrides).
