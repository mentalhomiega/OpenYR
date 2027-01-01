---
title: Laser trails
summary: "Fading laser lines that Phobos laser trail types draw behind moving objects and projectiles."
category: rendering-presentation
keys:
  - LaserTrail.Types
  - DrawType
  - FadeDuration
  - SegmentLength
  - IgnoreVertical
  - Thickness
  - IsIntense
  - CloakVisible
  - CloakVisible.DetectedOnly
related:
  - type: key
    id: Color
    scope: lasertrailtype
  - type: key
    id: IsHouseColor
    scope: lasertrailtype
  - type: key
    id: IsHouseColor
    scope: weapontype
---

A laser trail is a line of short laser segments that an object or a projectile leaves behind as it moves, each segment fading out over a number of frames. The keys follow the Phobos documentation's [Laser Trails](https://phobos.readthedocs.io/en/latest/New-or-Enhanced-Logics.html#laser-trails) section; this page describes what this engine does with them. Trails only change the picture: they take no part in the game's simulation or its multiplayer sync check, and a saved game does not keep them.

```ini title="artmd.ini"
[LaserTrailTypes]
0=RedStreak

[RedStreak] ; example LaserTrailType
Color=255,64,0
Thickness=2
FadeDuration=32
SegmentLength=64

[MyMissile] ; example projectile art
LaserTrail.Types=RedStreak

[MYTANK] ; example vehicle art
LaserTrail0.Type=RedStreak
LaserTrail0.FLH=-80,0,40
LaserTrail1.Type=RedStreak
LaserTrail1.FLH=-80,0,40
LaserTrail1.IsOnTurret=yes
```

## Trail types

A laser trail type is a section of `artmd.ini` that `[LaserTrailTypes]` lists. A key that names a type the list does not hold is ignored. [`DrawType`](/keys/drawtype/) picks a laser, an electric bolt or a radiation beam.

| Key | Effect |
|---|---|
| `Bolt.Color1` to `Bolt.Color3`, `Bolt.Disable1` to `Bolt.Disable3` | The colors of the three strands of a bolt, and the strands that do not show. |
| `Bolt.Arcs`, `Bolt.ZAdjust`, `IsAlternateColor` | The number of arcs of a bolt, its drawing depth and the second set of stock colors. |
| `Beam.Color`, `Beam.Amplitude` | The color of a beam, `RadColor` by default, and the height of its waves, 40 by default. |
| `DropPodOnly` | The object draws the trail only while it falls in a drop pod. |
| `IsHideable` | With `no`, the trail stays for a player who set `HideLaserTrailEffects=yes` in `[Phobos]` of the settings file. |

A bolt segment lasts 17 frames and a beam segment 15 without `FadeDuration`.

## Who draws a trail

A projectile draws one trail of each type its art's [`LaserTrail.Types`](/keys/lasertrail.types/) lists, from the point it was fired from to the point where it bursts. A voxel animation does the same with the `LaserTrail.Types` of its section in the rules.

An object type's art gives trails with numbered entries, starting at 0:

| Key | Value |
|---|---|
| `LaserTrailN.Type` | The laser trail type. The list of trails ends at the first number without one, or with one `[LaserTrailTypes]` does not list. |
| `LaserTrailN.FLH` | Where the trail starts, as forward, lateral and height offsets in leptons from the object's center, turned with the object as it is drawn. The default is `0,0,0`. |
| `LaserTrailN.IsOnTurret` | With `yes`, the offset turns with the turret as well, from the turret's `TurretOffset`. The default is `no`. |

An [attached effect type](/systems/attached-effect-types/) with [`LaserTrail.Type`](/keys/lasertrail.type/) adds one trail from the object's center while the object holds the effect.

An object inside a transport, or otherwise off the map, draws nothing, and its trails start afresh where it comes back.

## How a trail is drawn

A trail lays its next straight segment once its starting point is more than [`SegmentLength`](/keys/segmentlength/) leptons, in three dimensions, from where the last segment ended. With [`IgnoreVertical=yes`](/keys/ignorevertical/), a segment that moved 16 leptons or less across the ground on both map axes moves the trail on but is not drawn.

Each segment is drawn as an [`IsHouseColor=yes`](/keys/ishousecolor/#scope-weapontype) weapon's beam is: [`Thickness`](/keys/thickness/) pairs of lines on either side of the path, the first pair at half the trail's color and each further pair at half the one inside it. [`IsIntense=yes`](/keys/isintense/) starts the first pair at twice the color. The color is [`Color`](/keys/color/#scope-lasertrailtype), or with [`IsHouseColor=yes`](/keys/ishousecolor/#scope-lasertrailtype) the house laser color of the object's owner or of the house that fired the projectile. The segment fades to nothing over [`FadeDuration`](/keys/fadeduration/) frames.

## Cloaked objects

A cloaked object draws none of its trails unless their type is [`CloakVisible=yes`](/keys/cloakvisible/). With [`CloakVisible.DetectedOnly=yes`](/keys/cloakvisible.detectedonly/) as well, the trail of a cloaked object shows to its owner, its allies and observers, and to any other player only while the object stands where that player's sensors reach. While an object uncloaks, a trail that is not `CloakVisible` draws nothing and starts afresh from where the object is.
