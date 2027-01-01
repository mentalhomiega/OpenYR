---
title: Beams, bolts and firing animations
summary: "Phobos keys for the look of electric bolts and lasers, for animations that follow the firer, and for the damage along a beam."
category: weapons-projectiles
keys:
  - Bolt.Arcs
  - Bolt.Duration
  - Bolt.FollowFLH
  - EBoltZAdjust
  - EBoltZAdjust.ClampInitialDepthForBuilding
  - LaserPositionUpdate
  - LaserPositionUpdate.StopOnFirerConvert
  - LaserZAdjust
  - DiskLaser.Radius
  - DiskLaser
  - VisualScatter
  - VisualScatter.Min
  - VisualScatter.Max
  - Anim.Update
  - Anim
  - FiringAnim.Update
  - AmbientDamage.IgnoreTarget
  - AmbientDamage
  - AmbientDamage.Warhead
  - Warhead
related:
  - type: system
    id: weapon-firing
  - type: system
    id: weapon-targets
---

These keys go in a weapon's section. They follow the Phobos documentation. A key marked with a default of `[AudioVisual]` or `[General]` can also be set there, for all weapons that do not set it.

## Electric bolts

| Key | Default | Effect |
|---|---|---|
| `Bolt.Disable1`, `Bolt.Disable2`, `Bolt.Disable3` | `no` | Hides that strand of the bolt. |
| `Bolt.Arcs` | `8` | How often the line of the bolt is split into arcs. `0` draws a straight line. |
| `Bolt.Duration` | `17` | Frames the bolt lasts, from `1` to `31`. |
| `Bolt.FollowFLH` | `yes` for vehicles | The start of the bolt follows the firer. |
| `EBoltZAdjust` | `[AudioVisual]`, `0` | Added to the drawing depth of the bolt. Negative numbers bring it forward. |
| `EBoltZAdjust.ClampInitialDepthForBuilding` | `[AudioVisual]`, `yes` | The bolt of a structure is never moved back by the place of its mounting. |

## Lasers

| Key | Default | Effect |
|---|---|---|
| `LaserPositionUpdate` | `none` | The ends of the laser that follow their object: `none`, `firer`, `target` or `all`. The beam of a garrison stays at its window. |
| `LaserPositionUpdate.StopOnFirerConvert` | `[AudioVisual]`, `no` | The laser stops following a firer that changes its type. |
| `LaserZAdjust` | `[AudioVisual]`, `0` | Added to the drawing depth of the laser. |
| `DiskLaser.Radius` | `240` | Radius in leptons of the ring that a `DiskLaser=yes` weapon draws. |

`VisualScatter=yes` draws the end of a laser, bolt or radiation beam at a random place around the target, `VisualScatter.Min` to `VisualScatter.Max` cells away. Both are set in `[AudioVisual]` and are `0.03` and `0.13` by default. The damage is still done to the target.

## Firing animations

`Anim.Update=yes` keeps the weapon's `Anim` at the mounting while the firer turns, and changes it to the entry of the list for the new direction. `FiringAnim.Update` in `[AudioVisual]` is the default for all weapons.

## Damage along a beam

| Key | Default | Effect |
|---|---|---|
| `AmbientDamage.IgnoreTarget` | `[General]`, `no` | The `AmbientDamage` of a railgun or sonic wave leaves out the target. |
| `AmbientDamage.Warhead` | the weapon's `Warhead` | The warhead of the `AmbientDamage`. |
