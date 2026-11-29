---
key: PassengerDeletion.DontScore
scope: aircrafttype
summary: "With yes, an erased passenger counts as killed by nobody."
see_also: ["system:transports"]
when_omitted:
  kind: value
  value: "no"
---

With `no`, the transport is credited with the kill, which can earn it experience and counts for its owner's score. See [Erasing passengers](/systems/transports/#erasing-passengers).
