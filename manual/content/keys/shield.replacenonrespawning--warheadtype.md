---
key: Shield.ReplaceNonRespawning
scope: warheadtype
summary: "With yes, the attach type replaces a shield that is down and cannot come back."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "no"
---

A shield with no `Respawn` (and no [`Shield.Respawn.Amount`](/keys/shield.respawn.amount/) in force) that has been down for at least [`Shield.MinimumReplaceDelay`](/keys/shield.minimumreplacedelay/) frames is replaced. See [Attaching and removing](/systems/shields/#attaching-and-removing).
