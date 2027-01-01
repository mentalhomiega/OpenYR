---
title: Teleporting units
summary: "Phobos keys that give a type its own animations and delays when it teleports or is moved by a Chronosphere."
category: units-movement
keys:
  - WarpOut
  - WarpIn
  - WarpAway
  - Chronoshift.WarpOut
  - Chronoshift.WarpIn
  - ChronoTrigger
  - ChronoDistanceFactor
  - ChronoMinimumDelay
  - ChronoRangeMinimum
  - ChronoDelay
  - ChronoSpherePreDelay
  - ChronoSphereDelay
related:
  - type: system
    id: unit-motion
---

These keys go in the section of a unit. They follow the Phobos documentation. An absent key takes the value of the same name in `[General]`.

| Key | Effect |
|---|---|
| `WarpOut` | The animation where the unit disappears. |
| `WarpIn` | The animation where it appears. Without the key, the game plays `WarpOut` from `[General]` there too. |
| `WarpAway` | The animation when the unit is erased from time. |
| `Chronoshift.WarpOut`, `Chronoshift.WarpIn` | The same for a unit that a Chronosphere moves. The default is `WarpOut` and `WarpIn` of the unit. |
| `ChronoTrigger` | Whether the delay after a jump depends on the distance. |
| `ChronoDistanceFactor` | The distance, in leptons, that adds a frame to that delay. |
| `ChronoMinimumDelay` | The shortest delay. |
| `ChronoRangeMinimum` | The distance, in leptons, below which the delay is always the shortest. |
| `ChronoDelay` | The delay after a Chronosphere had to set the unit down on another cell than planned. |
| `ChronoSpherePreDelay` | The frames before a Chronosphere moves the unit. The default is `60`. |
| `ChronoSphereDelay` | The frames after that in which the unit cannot act and cannot be hit. The default is `0`. |

Where a key for an animation has more than one entry, each jump picks one at random.
