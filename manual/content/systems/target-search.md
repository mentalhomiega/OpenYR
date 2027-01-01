---
title: Search for targets
summary: "Phobos keys for which targets an object prefers, how far it looks and how often."
category: combat-targeting
keys:
  - ExtraThreat.IsThreat
  - ExtraThreat.InRange
  - ExtraThreatCoefficient.InRangeDistance
  - ExtraThreatCoefficient.Facing
  - ExtraThreatCoefficient.DistanceToLastTarget
  - AlwaysConsideredThreat
  - AreaGuardRange
  - GuardRange
  - MaxGuardRange
  - TargetZoneScanType
  - DisableOveroptimizationInTargeting
  - PlayerNormalTargetingDelay
  - AINormalTargetingDelay
  - NormalTargetingDelay
  - PlayerGuardAreaTargetingDelay
  - AIGuardAreaTargetingDelay
  - GuardAreaTargetingDelay
  - DistributeTargetingFrame
  - DistributeTargetingFrame.AIOnly
  - AutoTargetOwnPosition
  - AutoTargetOwnPosition.Self
related:
  - type: system
    id: target-selection
  - type: system
    id: weapon-targets
---

These keys go in the section of the object unless the table names another. They follow the Phobos documentation.

## Threat

An object picks the target with the highest threat. These keys add to the threat of a target, and are also read from `[General]` for the types that do not set them, except the last one. A negative value makes the object avoid such targets.

| Key | Default | Effect |
|---|---|---|
| `ExtraThreat.IsThreat` | `0` | Added when the target can fire at the object. |
| `ExtraThreat.InRange` | `0` | Added when the target is within range. |
| `ExtraThreatCoefficient.InRangeDistance` | `0` | Added for each cell between the two, when the target is within range. |
| `ExtraThreatCoefficient.Facing` | `0` | Multiplied by the turn the object needs to face the target. A full circle is 65536. Infantry ignore it. |
| `ExtraThreatCoefficient.DistanceToLastTarget` | `0` | Added for each cell between the target and the last one, up to 15 frames after that one was lost. |
| `AlwaysConsideredThreat` | `no` | For the target: it always counts as able to fire at the object. |

## Range and zone

| Key | Default | Effect |
|---|---|---|
| `AreaGuardRange` | | Cells. Used in place of `GuardRange` on area guard. |
| `MaxGuardRange` | `16` | Cells. The farthest that a guarding object looks. |
| `TargetZoneScanType` | `same` | Which targets a team or a search of the whole map may take: `same` for those the object can drive to, `any` for all, `inrange` for those it can also shoot from the nearest place it can drive to. |
| `DisableOveroptimizationInTargeting` in `[General]` | `no` | An object looks at every target in its range. Otherwise it stops at the first ring of cells around it that has one, so that a higher threat farther away is not seen. |

## Time

| Key | Default | Effect |
|---|---|---|
| `PlayerNormalTargetingDelay`, `AINormalTargetingDelay` | | Frames between two searches of an object of a player, or of the computer. Also in `[General]`. Without them [`NormalTargetingDelay`](/keys/normaltargetingdelay/) counts. |
| `PlayerGuardAreaTargetingDelay`, `AIGuardAreaTargetingDelay` | | The same on area guard, in place of [`GuardAreaTargetingDelay`](/keys/guardareatargetingdelay/). |
| `DistributeTargetingFrame` | `no` | The first search of an object is put off by 0 to 15 frames at random, so that objects placed together do not all search in the same frame. Also in `[General]`. |
| `DistributeTargetingFrame.AIOnly` in `[General]` | `yes` | Only objects of the computer are put off. |

## Fire without a target

| Key | Default | Effect |
|---|---|---|
| `AutoTargetOwnPosition` | `no` | The object does not search, and fires at the cell it stands on. |
| `AutoTargetOwnPosition.Self` | `no` | The object aims at itself. The game turns this into the cell it stands on, so the result is the same. |
