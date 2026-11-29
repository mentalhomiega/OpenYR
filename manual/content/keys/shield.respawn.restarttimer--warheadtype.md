---
key: Shield.Respawn.RestartTimer
scope: warheadtype
summary: "With yes, the warhead restarts a running respawn wait."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "no"
---

Without it a wait that is running keeps its share when the rate changes. A wait held back by a combat delay is not restarted. See [Warhead overrides](/systems/shields/#warhead-overrides).
