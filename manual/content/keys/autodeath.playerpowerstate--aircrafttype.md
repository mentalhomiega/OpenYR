---
key: AutoDeath.PlayerPowerState
scope: aircrafttype
summary: "The owner's power state that kills an object of this type."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "none"
---

`AutoDeath.PlayerPowerState` is a Phobos key. With `low` (or `consumer`), the object dies while its owner has low power, that is, uses more power than it makes. With `full` (or `normal`), it dies while its owner does not have low power. `none` sets no condition. An unknown value is ignored and written to the debug log.
