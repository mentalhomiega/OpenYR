---
title: Weapon delays, bursts and feedback
summary: "Phobos keys that make a shot wait, pace a burst, or let a weapon act on its own firer."
category: weapons-projectiles
keys:
  - DelayedFire.Duration
  - DelayedFire.Animation
  - DelayedFire.OpenToppedAnimation
  - DelayedFire.AnimIsAttached
  - DelayedFire.AnimOffset
  - DelayedFire.AnimOnTurret
  - DelayedFire.CenterAnimOnFirer
  - DelayedFire.RemoveAnimOnNoDelay
  - DelayedFire.PauseFiringSequence
  - DelayedFire.OnlyOnInitialBurst
  - DelayedFire.SkipInTransport
  - Burst.FireWithinSequence
  - Burst.Delays
  - Burst.NoDelay
  - ROF.RandomDelay
  - ChargeTurret.Delays
  - FeedbackWeapon
  - FireInTransport
  - FireOnce.ResetSequence
  - FireOnce
  - TurretRecoil.Suppress
related:
  - type: system
    id: firing-geometry
---

These keys go in a weapon's section. They follow the Phobos documentation.

## Delayed firing

`DelayedFire.Duration` makes each shot wait this many frames after the object is ready to fire. Two numbers give a range to draw from.

| Key | Default | Effect |
|---|---|---|
| `DelayedFire.Animation` | none | This animation plays when the wait starts. |
| `DelayedFire.OpenToppedAnimation` | none | The animation for a firer inside a transport. |
| `DelayedFire.AnimIsAttached` | `yes` | The animation moves with the firer. |
| `DelayedFire.AnimOffset` | the weapon's `FLH` | Where it appears, as forward, side and height in leptons. |
| `DelayedFire.AnimOnTurret` | `yes` | That place turns with the turret. |
| `DelayedFire.CenterAnimOnFirer` | `no` | The animation appears at the center of the firer. |
| `DelayedFire.RemoveAnimOnNoDelay` | `no` | The animation ends with the wait. |
| `DelayedFire.PauseFiringSequence` | `no` | A soldier holds the frame that fires until the wait is over. |
| `DelayedFire.OnlyOnInitialBurst` | `no` | Only the first shot of a burst waits. |
| `DelayedFire.SkipInTransport` | `no` | A firer inside a transport does not wait. |

An aircraft goes on with its attack run while a shot waits, so a long wait can cost it the shot.

## Bursts and reloading

| Key | Default | Effect |
|---|---|---|
| `Burst.FireWithinSequence` | `no` | A soldier fires its burst in one run of the firing sequence, with the pauses of `Burst.Delays`. Shots for which the sequence has no frames left are dropped, and the soldier reloads. |
| `Burst.NoDelay` | `no` | A soldier or vehicle fires the whole burst in one frame. |
| `ROF.RandomDelay` | `0,2` | Frames added to the reload, as a number or a range. `[General]` has the default for all weapons. |
| `ChargeTurret.Delays` | the reload time | How long a `ChargeTurret=yes` turret runs down after each shot of a burst. |

## Effects on the firer

| Key | Default | Effect |
|---|---|---|
| `FeedbackWeapon` | none | This weapon goes off at the firer with every shot. A firer inside an open-topped transport needs `FireInTransport=yes` on it. |
| `FireOnce.ResetSequence` | `yes` | With `no`, a soldier plays its firing sequence to the end after a `FireOnce=yes` shot. |
| `TurretRecoil.Suppress` | `no` | The barrel does not recoil from a shot of this weapon. |
