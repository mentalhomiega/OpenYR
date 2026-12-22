---
key: RetargetAccuracy
summary: The chance that a bomblet from a splitting projectile keeps the carrier's target.
see_also: [Splits, AirburstWeapon, Cluster, RetargetSelf]
when_omitted:
  kind: value
  value: "0"
---

Only a [`Splits=yes`](/keys/splits/) projectile reads the figure. Write it as a fraction from `0` to `1` or as a percentage: `75%` and `0.75` are the same assignment.

Each bomblet is decided separately:

1. If the carrier still has its target, the bomblet keeps that target at this chance.
2. Otherwise the bomblet draws a target at random from a list of candidates, and that entry is removed from the list.

`0` sends every bomblet to the random draw, and `1` sends every bomblet at the carrier's target. A carrier whose target in the air is gone before the burst, for example because it was destroyed, sends every bomblet to the draw. One whose target on the ground is gone aims at that target's cell from then on, so a bomblet keeps the cell at this chance.

The candidate list holds every object within five cells, or [`Splits.TargetingDistance`](/keys/splits.targetingdistance/), of the carrier's target. When the carrier was aimed at a cell, or its target is gone, the list is built around the carrier's position instead. If fewer than [`Cluster`](/keys/cluster/) objects are there, the list is padded with random cells up to three cells, or [`Splits.TargetCellRange`](/keys/splits.targetcellrange/), away in each direction from the same point, so every bomblet has something to aim at.

:::caution[Bomblets can target the firer's own side]
The candidate list includes the firer, its other vehicles, infantry, aircraft and structures, and those of its allies, when they are within five cells of the point the list is built around. A bomblet that draws the firer keeps it at the chance [`RetargetSelf.Probability`](/keys/retargetself.probability/) gives, an even chance by default, and otherwise draws again; the second draw can pick the firer too. [`RetargetSelf=no`](/keys/retargetself/) leaves the firer out of the list. A low figure against a target close to friendly units scatters bomblets onto them.
:::
