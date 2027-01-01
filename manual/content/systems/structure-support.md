---
title: Radar jammers and structures that mend units
summary: "Phobos keys for the radars that a jammer shuts down and for the healing that hospitals and machine shops give."
category: buildings-economy
keys:
  - RadarJamRadius
  - RadarJamHouses
  - RadarJamDelay
  - RadarJamAffect
  - RadarJamIgnore
  - InfantryGainSelfHeal
  - UnitsGainSelfHeal
  - SelfHealGainType
  - InfantryGainSelfHealCap
  - UnitsGainSelfHealCap
  - GainSelfHealAllowMultiplayPassive
  - MultiplayPassive
  - GainSelfHealFromPlayerControl
  - PlayerControl
  - GainSelfHealFromAllies
  - Pips.SelfHeal.Infantry
  - Pips.SelfHeal.Infantry.Offset
related:
  - type: system
    id: repair
---

These keys follow the Phobos documentation.

## Radar jammers

The keys apply to an object with `RadarJamRadius`.

| Key | Default | Effect |
|---|---|---|
| `RadarJamHouses` | `enemies` | The houses whose radars are jammed, seen from the owner of the jammer: `none`, `owner`, `allies`, `team`, `enemies`, `neutral` or `all`. Also in `[General]`. |
| `RadarJamDelay` | `15` | Frames between two checks. The shortest delay of all types counts for every jammer. Also in `[General]`. |
| `RadarJamAffect` | | The only structure types that are jammed. |
| `RadarJamIgnore` | | Structure types that are not jammed. |

## Structures that mend units

`InfantryGainSelfHeal` and `UnitsGainSelfHeal` of a structure heal the soldiers and vehicles of its owner.

| Key | Default | Effect |
|---|---|---|
| `SelfHealGainType` on the object | | `infantry` or `units` picks the kind of healing that the object gains, also for aircraft and structures, and `noheal` none. Without the key, soldiers and organic vehicles gain the first and other vehicles the second. |
| `InfantryGainSelfHealCap`, `UnitsGainSelfHealCap` in `[General]` | | Highest sum of the healing that counts at once. |
| `GainSelfHealAllowMultiplayPassive` in `[General]` | `yes` | Houses with `MultiplayPassive=yes` heal as well. |
| `GainSelfHealFromPlayerControl` in `[General]` | `no` | In a campaign, houses with `PlayerControl=yes` share the healing of the player's structures. |
| `GainSelfHealFromAllies` in `[General]` | `no` | The structures of allies count as well. |
| `Pips.SelfHeal.Infantry`, `.Units`, `.Buildings` in `[AudioVisual]` | `13,20` | Frames of `PIPS.SHP` that show the healing of the first and of the second kind on a soldier, a vehicle or a structure. |
| `Pips.SelfHeal.Infantry.Offset`, `.Units.Offset`, `.Buildings.Offset` in `[AudioVisual]` | | Position of that symbol in pixels. |
