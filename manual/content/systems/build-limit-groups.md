---
title: Build limits for groups of types
summary: "Phobos keys that give several types one build limit and raise it with other objects."
category: buildings-economy
keys:
  - BuildLimitGroup.Types
  - BuildLimit
  - BuildLimitGroup.Nums
  - BuildLimitGroup.Factor
  - BuildLimitGroup.ContentIfAnyMatch
  - BuildLimitGroup.NotBuildableIfQueueMatch
  - BuildLimitGroup.ExtraLimit.Types
  - BuildLimitGroup.ExtraLimit.Nums
  - BuildLimitGroup.ExtraLimit.MaxCount
  - BuildLimitGroup.ExtraLimit.MaxNum
related:
  - type: system
    id: production
---

`BuildLimitGroup.Types` ties the limit of a type to the number of objects that its owner has of a whole group. Objects under construction count as owned. The keys go in the section of the type that is limited and follow the Phobos documentation. `BuildLimit` keeps its effect beside them.

| Key | Default | Effect |
|---|---|---|
| `BuildLimitGroup.Types` | | Types in the group. |
| `BuildLimitGroup.Nums` | | One number is the limit for the sum of the group. A number for each type gives each its own limit, and the type is held back once all of them are reached. |
| `BuildLimitGroup.Factor` | `1` | How much one object of this type counts in any group. |
| `BuildLimitGroup.ContentIfAnyMatch` | `no` | With a number for each type, one limit that is reached is enough. Also in `[General]`. |
| `BuildLimitGroup.NotBuildableIfQueueMatch` | `no` | Objects in the queue count as well when the limit decides whether the type is on offer. Also in `[General]`. |
| `BuildLimitGroup.ExtraLimit.Types` | | Types that raise the limits while their owner has them. |
| `BuildLimitGroup.ExtraLimit.Nums` | | How much one object of each of these types adds. |
| `BuildLimitGroup.ExtraLimit.MaxCount` | | The highest number of objects of each that counts, or `0` for no end. |
| `BuildLimitGroup.ExtraLimit.MaxNum` | `0` | The highest value that a limit is raised to, or `0` for no end. |

Orders that a queue holds beyond the limit are taken out of it.
