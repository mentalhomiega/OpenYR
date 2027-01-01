---
title: Passengers of a transport
summary: "Phobos keys for the owner of passengers, when they fire from an open transport, and what becomes of them when the driver is killed."
category: units-movement
keys:
  - ReloadInTransport
  - NoQueueUpToUnload.Buildings
  - NoQueueUpToEnter.Buildings
  - Passengers.SyncOwner
  - Passengers.SyncOwner.RevertOnExit
  - AutoDeath.OnOwnerChange.IgnoreRevertOnExit
  - AutoDeath.OnOwnerChange
  - OpenTopped
  - OpenTopped.AllowFiringIfDeactivated
  - OpenTopped.AllowFiringIfAttackedByLocomotor
  - OpenTopped.ShareTransportTarget
  - OpenTopped.DecloakToFire
  - OpenTopped.FireWhileMoving
  - OpenTopped.FireWhileMoving.BasedOnDestination
  - OpenTransport.FireWhileMoving
  - FireWhileMoving
  - KillDriver
  - Operator
  - DriverKilled.KeptPassengers
  - DriverKilled.KillPassengers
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

## Fire from an open transport

These keys are for a transport with `OpenTopped=yes`. Each is also read from `[General]`, for the types that do not set it.

| Key | Default | Effect |
|---|---|---|
| `OpenTopped.AllowFiringIfDeactivated` | `yes` | The passengers fire while the transport has no power or is under an EMP. |
| `OpenTopped.AllowFiringIfAttackedByLocomotor` | `yes` | They fire while a Magnetron or the like holds the transport. |
| `OpenTopped.ShareTransportTarget` | `yes` | A target that the transport is ordered to attack becomes theirs as well. |
| `OpenTopped.DecloakToFire` | `no` | Their fire brings a cloaked transport out of its cloak. |
| `OpenTopped.FireWhileMoving` | `yes` | They fire while the transport moves. |
| `OpenTopped.FireWhileMoving.BasedOnDestination` | `no` | The transport counts as moving for as long as it has a destination, and not only while it is in motion. |
| `OpenTransport.FireWhileMoving` | `yes` | For the passenger: it fires from a moving transport. |

When one of the two `FireWhileMoving` keys is set, a weapon with `FireWhileMoving=no` does not fire from a moving transport either.

## Driver killed

A vehicle whose driver is killed by a warhead with `KillDriver=yes` lets its passengers climb out. A passenger that is the `Operator` of the vehicle dies. These keys are also read from `[CombatDamage]`, for the types that do not set them.

| Key | Default | Effect |
|---|---|---|
| `DriverKilled.KeptPassengers` | `no` | The passengers stay inside. This counts when the vehicle goes to a house that takes no part in the battle. |
| `DriverKilled.KillPassengers` | `no` | They die with the driver. |

## Structures and reloading

`NoQueueUpToEnter.Buildings` and `NoQueueUpToUnload.Buildings` in `[General]` are the values for structures that do not set `NoQueueUpToEnter` or `NoQueueUpToUnload`. An object with `ReloadInTransport=yes` also reloads inside a transport.
