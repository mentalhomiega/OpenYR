---
key: Explodes.KillPassengers
scope: aircrafttype
summary: "With no, the passengers of an exploding object are not killed before it explodes."
see_also: ["system:transports", "Explodes"]
when_omitted:
  kind: inherited
  note: "[General] Explodes.KillPassengers, which is yes by default."
---

An `Explodes=yes` object, one whose rank grants the explodes ability, and one that dies while its current weapon is `Suicide=yes` kill their passengers, credited to the attacker, just before the death weapon goes off. With `no`, the passengers are left to the usual rules for [losing the transport](/systems/transports/#losing-the-transport): on a vehicle they get out when they can.
