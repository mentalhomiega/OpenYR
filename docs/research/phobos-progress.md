# Phobos support progress

This page ranks the Phobos tags that Mental Omega 3.3.6 (MO) and the Gedo Edition overlay (Gedo) use and that the engine does not read yet, and records what is done. [`phobos-tags.md`](phobos-tags.md) owns the full table; a tick there marks a tag the engine reads.

## How the list was made

[`tools/mod_scan.py`](tools/mod_scan.py) with `--list-unknown` was run on `game/Mods/MentalOmega` and `game/Mods/GedoEdition`. A second pass matched every row of `phobos-tags.md` against the sections that use it: a key counts for a row only in a section of the row's kind, found from the rules lists (`[BuildingTypes]` and the like), the `Projectile=`, `Warhead=` and weapon keys, and the art sections of those types. It also read the loose maps in each folder (790 in MO, 1206 in Gedo, most of them Gedo community maps) and Gedo's `uimd.ini`. Stock keys that Phobos only extends to another kind of section, such as `Power` or `FireUp`, are counted only where they appear in that other kind; MO and Gedo use them in their stock meaning, so they are left out.

The ticks in `phobos-tags.md` were checked against the code on 2026-11-28: 20 rows that the engine already read had no tick (among them `AirburstSpread`, `BallisticScatter.Min` and `.Max`, `Strafing.Shots`, `SpyEffect.Custom`, `LowSelectionPriority`, the animation `Weapon` and `Damage.Delay`, and the `Insignia.<rank>` and `InsigniaFrame.<rank>` keys), and no ticked row was unread.

## Coverage

| | Branch start | Now |
|---|---|---|
| Phobos tags MO or Gedo use (rules, art, maps, `uimd.ini`) | 27 of 106 read (25%) | 29 of 106 (27%) |
| Of those, in MO and Gedo rules and art, not maps or `uimd.ini` | 18 of 51 read (35%) | 20 of 51 (39%) |
| All rows of `phobos-tags.md` | 41 of 2204 ticked; 61 after the tick check (2.8%) | 63 of 2205 (2.9%) |

The second line is what plain MO and the Gedo campaign need; the map keys come mostly from Gedo community maps.

## Done on branch phobos-complete

| Feature | Tags | Tests | Built and tested |
|---|---|---|---|
| Burst delays | `Burst.Delays` | unit `phobosrules`; autotest `phobos-burst` | not yet |
| Burst firing offsets | `<weapon>FLH.Burst<n>` and the `Elite` forms | autotest `phobos-burst` | not yet |

The save revision went from 154 to 155 with the first feature; later features on the branch add to the same revision.

The autotest step `firelog 1` was added for these tests: it logs each projectile's firing frame, burst index and starting point.

## Still to do, ranked

Counts are occurrences: MO rules and art / Gedo rules and art / Gedo maps.

### Gedo rules and art

| Rank | Feature | Tags | Use |
|---|---|---|---|
| 1 | Weapon target filters | `CanTarget`, `CanTargetHouses` | 0 / 1 / 10 |
| 2 | Automatic death | `AutoDeath.Behavior`, `AutoDeath.TechnosDontExist` | 0 / 1 / 1 each |
| 3 | Single-colour lasers | `IsSingleColor` | 0 / 2 / 2 |
| 4 | Laser trails | `[LaserTrailTypes]`, `LaserTrail.Types` (projectile art), `Color`, `IsHouseColor`, `FadeDuration`, `Thickness`, `SegmentLength`, `IgnoreVertical`, `IsIntense` | 0 / 1 / 0 each |
| 5 | Interceptable projectiles | `Interceptable` (Gedo sets `no`, which changes nothing until a mod has interceptors) | 0 / 1 / 0 |
| 6 | Transport boarding and unloading | `NoQueueUpToEnter`, `NoQueueUpToUnload`, `AmphibiousEnter`, `AmphibiousUnload` (`[General]`, all `true` in Gedo) | 0 / 1 / 0 each |
| 7 | Harvester rescan | `HarvesterScanAfterUnload` (`[General]`, `true` in Gedo) | 0 / 1 / 0 |
| 8 | Aircraft missions | `ExtendedAircraftMissions` (`[General]`, `true` in Gedo) | 0 / 1 / 0 |
| 9 | Building selection and queue | `BuildingTypeSelectable`, `BuildingProductionQueue` (`[General]`, `true` in Gedo) | 0 / 1 / 0 each |
| 10 | Superweapon sidebar | `SuperWeaponSidebar.AllowByDefault`, the Side `SuperWeaponSidebar.OnPCX`, `.OffPCX`, `.TopPCX`, `.CenterPCX`, `.BottomPCX`, and in `uimd.ini` `SuperWeaponSidebar`, `.Pyramid`, `.Interval`, `.LeftOffset`, `.CameoHeight`, `.Max`, `.MaxColumns` | 0 / 1 or 4 / 0 each |
| 11 | Sidebar counters | `PowerDelta.Show`, `.ConditionYellow`, `.ConditionRed`, `HarvesterCounter.Show`, `.ConditionYellow`, `.ConditionRed` (`uimd.ini`) | Gedo `uimd.ini` |

Set to the Phobos default, so nothing to do until a mod changes them: `SkirmishUnlimitedColors=false`, `SuperWeaponSidebarKeysEnabled=false`, `ExtendedToolTips=no`, `DisableEmptySpawnPositions=no`. `DebugKeysEnabled=no` (MO and Gedo) turns off Phobos debug hotkeys this engine does not have.

### Gedo maps

| Rank | Feature | Tags | Gedo map occurrences |
|---|---|---|---|
| 12 | Shrapnel targets | `Shrapnel.AffectsGround`, `Shrapnel.AffectsBuildings` | 35 each |
| 13 | Passengers of an exploding transport | `Explodes.KillPassengers` | 11 |
| 14 | Sidebar order | `CameoPriority` | 10 |
| 15 | Tooltip text | `UIDescription` | 29 |
| 16 | Split projectile retarget | `RetargetSelf` (Ares has the same key) | 15 |
| 17 | Multi mind control | `MultiMindControl.ReleaseVictim` | 3 |
| 18 | Critical hits | `Crit.Chance`, `Crit.ExtraDamage`, `Crit.AnimList`, `ImmuneToCrit` | 2, 2, 2, 1 |
| 19 | Warhead side effects | `RemoveDisguise`, `RemoveMindControl`, `DecloakDamagedTargets` | 2, 1, 1 |
| 20 | Cluster scatter | `ClusterScatter.Min`, `ClusterScatter.Max` | 2 each |
| 21 | Warhead-launched superweapons | `LaunchSW`, `LaunchSW.RealLaunch`, `LaunchSW.IgnoreInhibitors` | 2 each |
| 22 | Extra warheads | `ExtraWarheads`, `ExtraWarheads.DamageOverrides` | 1 each |
| 23 | Smaller switches | `NoManualMove`, `OpenTopped.IgnoreRangefinding`, `SubjectToGround`, `AreaFire.Target`, `RadialIndicatorVisibility` | 1 each |
| 24 | Shields | `ShieldType`, `Shield.Penetrate`, `Shield.Steal`, `Shield.Assimilate` | 1 each; the one map names a shield type it never defines |

After these, the rest of `phobos-tags.md` follows the order in [`priorities.md`](priorities.md).
