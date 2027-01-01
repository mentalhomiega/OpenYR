---
title: Weapon mountings and sequence rates of soldiers
summary: "Phobos art keys for where a prone or deployed soldier fires from and how fast its sequences play."
category: units-movement
keys:
  - PrimaryFireFLH
  - SecondaryFireFLH
  - PronePrimaryFireFLH
  - ProneSecondaryFireFLH
  - DeployedPrimaryFireFLH
  - DeployedSecondaryFireFLH
  - Sequence
related:
  - type: system
    id: firing-geometry
---

These keys follow the Phobos documentation.

## Weapon mountings

The keys go in the art section of the soldier, beside `PrimaryFireFLH` and `SecondaryFireFLH`, which apply without them.

| Key | Effect |
|---|---|
| `PronePrimaryFireFLH`, `ProneSecondaryFireFLH` | Where the weapon is mounted while the soldier is prone, as forward, sideways and height. |
| `DeployedPrimaryFireFLH`, `DeployedSecondaryFireFLH` | The same while it is deployed. |
| The same keys with `.Burst0`, `.Burst1`, ... | The place for one shot of a burst. With `Elite` in front of the key it is for an elite soldier. |

The burst places of a standing soldier, such as `PrimaryFireFLH.Burst0`, do not apply while it is prone or deployed.

## Sequence rates

`<Sequence>` stands for the name of a sequence as it is written in the sequence section, for example `Walk` or `Deploy`.

| Key | Section | Effect |
|---|---|---|
| `<Sequence>Rate` | The sequence section that `Sequence` names, or the art section when it names none | Frames that each stage stays. `0` stands still. |
| `<Sequence>Normalized` | The same | The rate follows the game speed. |
| `Sequence.<Sequence>.DefaultRate` | `[AudioVisual]` | The rate for soldiers without a key. |
| `Sequence.<Sequence>.DefaultNormalized` | `[AudioVisual]` | The same for the game speed. |

Without a key the rates of the original game apply.
