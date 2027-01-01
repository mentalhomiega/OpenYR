---
title: Trees and ore
summary: "Phobos keys for what trees do when hurt, destroyed, driven over or built on, for the ore they drop, and for ore on slopes."
category: maps-scenarios
keys:
  - SpawnsTiberium
  - TiberiumToSpawn
  - ConditionYellow
  - DestroyAnim
  - IsPassable
  - Terrain.IsPassable
  - Terrain.CanBeBuiltOn
  - Tibtree.IsPassable
  - Tibtree.CanBeBuiltOn
  - NewINIFormat
  - ZAdjust
  - Palette
  - Tiberium
related:
  - type: system
    id: tiberium
---

These keys follow the Phobos documentation. Those without a section in the table go in the section of the terrain object.

## Ore trees

They apply to a terrain object with `SpawnsTiberium=yes`.

| Key | Effect |
|---|---|
| `SpawnsTiberium.Type` | The number of the kind of ore, from 0. Without it `TiberiumToSpawn` applies. |
| `SpawnsTiberium.Range` | How far from the tree a patch can lie, in cells. The default is 1. |
| `SpawnsTiberium.GrowthStage` | The stage of a new patch, or two numbers for a random one between them. The default is 3. |
| `SpawnsTiberium.CellsPerAnim` | The patches of one run of the animation, or two numbers for a random amount. The default is 1. |
| `SpawnsTiberium.Particle` | A particle that appears at the tree each time it drops ore. |

Ore goes to a random free cell within the range. A tree without any of the first four keys drops ore as in the original game.

## Damage and destruction

| Key | Effect |
|---|---|
| `HasDamagedFrames` | The artwork has frames for a hurt tree after the whole ones. They show at or below `ConditionYellow.Terrain`. |
| `ConditionYellow.Terrain` in `[AudioVisual]` | That share of the strength. The default is `ConditionYellow`. |
| `HasCrumblingFrames` | The artwork has frames for the fall after the whole and the hurt ones, up to half of all frames. They play before the tree goes. |
| `CrumblingSound` | The sound when the fall starts. |
| `DestroyAnim`, `DestroySound` | The animation and the sound when the tree is gone. One of several animations plays at random. |
| `AnimationLength` | The frames of one run of an animated tree. The default is half of the frames in the file, or a quarter with `HasDamagedFrames=yes`. |

## Driving and building over trees

| Key | Effect |
|---|---|
| `IsPassable` | Objects move through the cell, and the pointer orders a move there unless the force fire key is held. |
| `CanBeBuiltOn` | A structure or a wall can be placed on the tree, which goes away. |
| `Terrain.IsPassable`, `Terrain.CanBeBuiltOn` in `[General]` | The values for all trees that drop no ore. |
| `Tibtree.IsPassable`, `Tibtree.CanBeBuiltOn` in `[General]` | The values for ore trees. |

## Overlays

A map with `NewINIFormat=5` in `[Basic]` keeps two bytes for the overlay type of each cell, so it can use types with a number above 254. Editors without support for it damage such a map.

These keys go in the art section of the overlay.

| Key | Effect |
|---|---|
| `ZAdjust` | How much nearer to the viewer the overlay is drawn. Negative numbers put it farther back. The default is 0. |
| `Palette` | The palette of a wall, written as for a structure. The wall then shows the colors of the house that owns it. |

## Radar colors and slopes

| Key | Effect |
|---|---|
| `MinimapColor` | The color of the tree, or of the kind of ore when it stands in the section of one, on the radar. |
| `AllowRamps` in the section of a kind of ore | That kind grows, spreads and drops on the four straight slopes. |

`AllowRamps` needs artwork: the overlay list must have the eight slope overlays after the twelve flat ones of the kind, each with `Tiberium=yes`. Without them the key does nothing.
