# Phobos support progress

This page ranks the Phobos tags that Mental Omega 3.3.6 (MO) and the Gedo Edition overlay (Gedo) use and that the engine does not read yet, and records what is done. [`phobos-tags.md`](phobos-tags.md) owns the full table; a tick there marks a tag the engine reads.

## How the list was made

[`tools/mod_scan.py`](tools/mod_scan.py) with `--list-unknown` was run on `game/Mods/MentalOmega` and `game/Mods/GedoEdition`. A second pass matched every row of `phobos-tags.md` against the sections that use it: a key counts for a row only in a section of the row's kind, found from the rules lists (`[BuildingTypes]` and the like), the `Projectile=`, `Warhead=` and weapon keys, and the art sections of those types. It also read the loose maps in each folder (790 in MO, 1206 in Gedo, most of them Gedo community maps) and Gedo's `uimd.ini`. Stock keys that Phobos only extends to another kind of section, such as `Power` or `FireUp`, are counted only where they appear in that other kind; MO and Gedo use them in their stock meaning, so they are left out.

The ticks in `phobos-tags.md` were checked against the code on 2026-11-28: 20 rows that the engine already read had no tick (among them `AirburstSpread`, `BallisticScatter.Min` and `.Max`, `Strafing.Shots`, `SpyEffect.Custom`, `LowSelectionPriority`, the animation `Weapon` and `Damage.Delay`, and the `Insignia.<rank>` and `InsigniaFrame.<rank>` keys), and no ticked row was unread.

## Coverage

| | Branch start | Now |
|---|---|---|
| Phobos tags MO or Gedo use (rules, art, maps, `uimd.ini`) | 27 of 106 read (25%) | 51 of 106 (48%) |
| Of those, in MO and Gedo rules and art, not maps or `uimd.ini` | 18 of 51 read (35%) | 25 of 51 (49%) |
| All rows of `phobos-tags.md` | 41 of 2204 ticked; 61 after the tick check (2.8%) | 121 of 2205 (5.5%) |

The second line is what plain MO and the Gedo campaign need; the map keys come mostly from Gedo community maps.

## Done on branch phobos-complete

| Feature | Tags | Tests | Built and tested |
|---|---|---|---|
| Burst delays | `Burst.Delays` | unit `phobosrules`; autotest `phobos-burst` | not yet |
| Burst firing offsets | `<weapon>FLH.Burst<n>` and the `Elite` forms | autotest `phobos-burst` | not yet |
| Weapon target filters | `CanTarget`, `CanTargetHouses` | unit `phobosrules`; autotest `phobos-cantarget` | not yet |
| Automatic death | all 22 `AutoDeath.*` keys, `[CombatDamage]` `AutoDeath.AllowLimboed`, `.TechnosDontExist.AllowLimboed`, `.TechnosExist.AllowLimboed` | unit `phobosrules`; autotest `phobos-autodeath` | not yet |
| Single-colour lasers | `IsSingleColor` | autotest `phobos-singlecolor` | not yet |
| Harvester rescan | `HarvesterScanAfterUnload` (`[General]` and VehicleType) | autotest `phobos-harvester-rescan` | not yet |
| Shrapnel targets | `Shrapnel.AffectsGround`, `Shrapnel.AffectsBuildings` (`[CombatDamage]` and projectile) | autotest `phobos-shrapnel` | not yet |
| Warhead side effects | `RemoveDisguise`, `RemoveMindControl`, `RemoveMindControl.Silent`, `MindControl.Permanent.ReplaceSilent`, `DecloakDamagedTargets` (warhead and `[General]`) | unit `phobosrules`; autotest `phobos-warhead-effects` | not yet |
| Cluster scatter | `ClusterScatter.Min`, `ClusterScatter.Max` | autotest `phobos-cluster-scatter` | not yet |
| Radial indicator visibility | `RadialIndicatorVisibility` | autotest `phobos-radial-visibility` | not yet |
| No manual move | `NoManualMove` | autotest `phobos-nomanualmove` | not yet |
| AreaFire target | `AreaFire.Target` | unit `phobosrules`; autotest `phobos-areafire-target` | not yet |
| Open-topped range | `OpenTopped.IgnoreRangefinding` (type and `[General]`) | autotest `phobos-opentopped-range` | not yet |
| Sidebar order | `CameoPriority` (type and superweapon), `SortCameoByName` | autotest `phobos-cameo-priority` | not yet |
| Extra warheads | `ExtraWarheads`, `.DamageOverrides`, `.DetonationChances`, `.FullDetonation`, `.RollChances`, `.RandomWeights<n>` | unit `phobosrules`; autotest `phobos-extra-warheads` | not yet |
| Mind control enhancements | `MultiMindControl.ReleaseVictim`, `MindControl.IgnoreSize`, `MindControlLink.VisibleToHouse` (type and `[General]`), `MindControlSize`, `MindControlRangeLimit` | unit `phobosrules`; autotest `phobos-mind-control` | not yet |

None of these commits has been compiled yet, and no unit test or autotest has run; the autotests have no recorded logs under `regress/` yet.

The save revision went from 154 to 155 with the first feature; later features on the branch add to the same revision.

Autotest steps added for these tests: `firelog 1` logs each projectile's firing frame, burst index and starting point, `lasers` logs the colour mode and thickness of every laser on the map, `radial` whether the player sees a structure's radial indicator, and `canmove` whether an object takes the player's move orders.

Known differences from Phobos:

- AutoDeath checks each object in its own AI pass; Phobos checks the existence and power conditions once per type and owner, so an object can end one frame earlier or later.
- AutoDeath checks passengers only once they have been on the map; garrison occupants are not checked.
- `CanTarget` does not switch Gattling stages or the weapons of multi-turret objects.
- `RadialIndicatorVisibility` changes nothing until a mod sets it. Phobos defaults it to `allies`, which would show allied structures' rings in stock games; the owner always sees the ring.
- `MindControlLink.VisibleToHouse` has no autotest, since the links are only drawn.
- The shots of an `AirburstWeapon` that bursts over cells set off that weapon's `ExtraWarheads`; Phobos sets off none for any `AirburstWeapon`. The bomblets of a `Splits=yes` projectile set off none, as in Phobos.
- `CameoPriority` and `SortCameoByName` apply to Yuri's Revenge's order only, not to `UseCameoSortOrder=yes`.

Findings outside the Phobos keys:

- The engine never kills the passengers of an object with `Explodes=yes` or a suicide weapon, which the original game does. `Explodes.KillPassengers` waits on that fix.
- Gedo's laser trail art (`[SMELMISL]`) is not set on any projectile, so laser trails change nothing in Gedo yet.
- `NoQueueUpToEnter`, `NoQueueUpToUnload`, `AmphibiousEnter` and `AmphibiousUnload` (all on in Gedo's `[General]`) wait on the stock unload and boarding paths. Phobos changes gamemd's checks in `UnitClass::Mission_Unload` (0x73D630), `TechnoClass::CanDeploySlashUnload` (0x70107A) and the boarding radio handler (0x73796B), but the engine's unload is the older queue-and-door sequence and has no water check at those points. Matching the stock behaviour first needs runtime comparison.
- `UIDescription` shows only in Phobos extended tooltips, which Gedo leaves off (`ExtendedToolTips=no`), so it changes nothing in Gedo.

## Still to do, ranked

Counts are occurrences: MO rules and art / Gedo rules and art / Gedo maps.

### Gedo rules and art

| Rank | Feature | Tags | Use |
|---|---|---|---|
| 4 | Laser trails | `[LaserTrailTypes]`, `LaserTrail.Types` (projectile art), `Color`, `IsHouseColor`, `FadeDuration`, `Thickness`, `SegmentLength`, `IgnoreVertical`, `IsIntense` | 0 / 1 / 0 each |
| 5 | Interceptable projectiles | `Interceptable` (Gedo sets `no`, which changes nothing until a mod has interceptors) | 0 / 1 / 0 |
| 6 | Transport boarding and unloading | `NoQueueUpToEnter`, `NoQueueUpToUnload`, `AmphibiousEnter`, `AmphibiousUnload` (`[General]`, all `true` in Gedo) | 0 / 1 / 0 each |
| 8 | Aircraft missions | `ExtendedAircraftMissions` (`[General]`, `true` in Gedo) | 0 / 1 / 0 |
| 9 | Building selection and queue | `BuildingTypeSelectable`, `BuildingProductionQueue` (`[General]`, `true` in Gedo) | 0 / 1 / 0 each |
| 10 | Superweapon sidebar | `SuperWeaponSidebar.AllowByDefault`, the Side `SuperWeaponSidebar.OnPCX`, `.OffPCX`, `.TopPCX`, `.CenterPCX`, `.BottomPCX`, and in `uimd.ini` `SuperWeaponSidebar`, `.Pyramid`, `.Interval`, `.LeftOffset`, `.CameoHeight`, `.Max`, `.MaxColumns` | 0 / 1 or 4 / 0 each |
| 11 | Sidebar counters | `PowerDelta.Show`, `.ConditionYellow`, `.ConditionRed`, `HarvesterCounter.Show`, `.ConditionYellow`, `.ConditionRed` (`uimd.ini`) | Gedo `uimd.ini` |

Set to the Phobos default, so nothing to do until a mod changes them: `SkirmishUnlimitedColors=false`, `SuperWeaponSidebarKeysEnabled=false`, `ExtendedToolTips=no`, `DisableEmptySpawnPositions=no`. `DebugKeysEnabled=no` (MO and Gedo) turns off Phobos debug hotkeys this engine does not have.

### Gedo maps

| Rank | Feature | Tags | Gedo map occurrences |
|---|---|---|---|
| 13 | Passengers of an exploding transport | `Explodes.KillPassengers` | 11 |
| 15 | Tooltip text | `UIDescription` | 29 |
| 16 | Split projectile retarget | `RetargetSelf` (Ares has the same key) | 15 |
| 18 | Critical hits | `Crit.Chance`, `Crit.ExtraDamage`, `Crit.AnimList`, `ImmuneToCrit` | 2, 2, 2, 1 |
| 21 | Warhead-launched superweapons | `LaunchSW`, `LaunchSW.RealLaunch`, `LaunchSW.IgnoreInhibitors` | 2 each |
| 23 | Ground line of fire | `SubjectToGround` | 1 |
| 24 | Shields | `ShieldType`, `Shield.Penetrate`, `Shield.Steal`, `Shield.Assimilate` | 1 each; the one map names a shield type it never defines |

After these, the rest of `phobos-tags.md` follows the order in [`priorities.md`](priorities.md).
