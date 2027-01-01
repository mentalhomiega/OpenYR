---
title: Passengers of a transport
summary: "Phobos keys for the owner of passengers, when they fire from an open transport, and what becomes of them when the driver is killed."
category: units-movement
related:
  - type: system
    id: capture
  - type: system
    id: weapon-targets
---

These keys go in the section of the transport unless the table names another. They follow the Phobos documentation.

## Owner

| Key | Default | Effect |
|---|---|---|
| `Passengers.SyncOwner` | `no` | The passengers change their owner together with the transport. Also in `[General]`, for the types that do not set it. |
| `Passengers.SyncOwner.RevertOnExit` | `yes` | They go back to their own house as they leave. Also in `[General]`. |
| `AutoDeath.OnOwnerChange.IgnoreRevertOnExit` | `no` | For the passenger: this way back is no change of owner for `AutoDeath.OnOwnerChange`. Also in `[CombatDamage]`. |
