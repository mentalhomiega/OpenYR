# Ares support progress

This page ranks the Ares tags the engine does not read yet and tracks the work on them. Every tag comes from the public [Ares documentation](https://ares-developers.github.io/Ares-docs/); [`ares-tags.md`](ares-tags.md) describes each one, and [`ares-bugfixes.md`](ares-bugfixes.md) lists the behaviour changes that have no tag.

## How the figures are made

[`tools/tag_progress.py`](tools/tag_progress.py) counts a tag as read when a string literal in `code/` names it, exactly or through a printf-style pattern such as `Versus.%s`. A read tag can still lack part of its documented behaviour, so the figures are an upper bound on what works. Use counts are the key occurrences in the rules, art and AI files of Mental Omega and of Gedo Edition, including the files they pull in; a family name such as `Versus.<x>` counts every key it matches.

```
python docs/research/tools/tag_progress.py <game>/Mods/MentalOmega <game>/Mods/GedoEdition --tick docs/research/ares-tags.md
```

`--tick` adds the tick to the rows of `ares-tags.md` whose tag the source reads. Rows whose first cell is not a tag name, such as trigger events, script actions and command-line switches, keep the ticks set by hand.

## Coverage

| | Tags | Read before this work (28 November 2026) | Read now |
|---|---:|---:|---:|
| Used by Mental Omega or Gedo Edition | 472 | 441 (93.4%) | 445 (94.3%) |
| All tag names in `tools/data/ares.txt` | 801 | 580 (72.4%) | 594 (74.2%) |
| Rows of `ares-tags.md` with a tick | 1107 | 119 before the ticks were refreshed, 650 after | 650 |

The figures under "Read now" count the commits listed under [Not yet built or tested](#not-yet-built-or-tested).

## Unread tags that Mental Omega or Gedo Edition use

Ranked by use; the number is the uses in Mental Omega and in Gedo Edition.

| Rank | Tags | Uses | Size | Notes |
|---:|---|---|---|---|
| 1 | `CampaignScore.OverParTheme`, `CampaignScore.UnderParTheme`, `CampaignScore.Transition` (Side) | 4, 4, 1 | small | Score screen themes and the transition shape per side. |
| 2 | `Refinery.UseStorage` (BuildingType) | 4 | large | Refineries store ore for silos; needs the storage model and the `PipScale=Tiberium` pips. |
| 3 | `Missile.*` flight keys (AircraftType): `Acceleration`, `Altitude`, `BodyLength`, `Damage`, `EliteDamage`, `LazyCurve`, `PauseFrames`, `PitchFinal`, `PitchInitial`, `RaiseRate`, `TiltFrames`, `TurnRate` | 3 each | medium | `Missile.Custom`, `Missile.Warhead`, `Missile.Weapon` and the anims are read; the flight profile still comes from `[General]` V3, DMisl and CMisl keys. |
| 4 | `DockUnloadCell`, `DockUnloadFacing` (art, BuildingType) | 2, 0 | small | Refinery dock cell and facing. |
| 5 | `MaxSize` (TunnelType) | 2 | small | The rest of the tunnel network is read; this is its size limit. |
| 6 | `PrismForwarding.*` (BuildingType): `BreakSupport`, `EliteSupportWeapon`, `MaxChainLength`, `SupportWeapon`, `ToAllies` | 2 each | large | Whole subsystem; [`specs/prism-forwarding.md`](specs/prism-forwarding.md). Eight further `PrismForwarding.*` keys are unused. |
| 7 | `AI.BaseDefenses`, `AI.BaseDefenseCounts` (Side) | 1 | medium | Per-side base defence lists for the AI. |
| 8 | `DebugKeysEnabled` ([GlobalControls]) | 1 | small | Turns the debug hotkeys off. |
| 9 | `InfantryHeal` ([MouseCursors] name) | 1 | small | Named cursor over allied infantry that can be healed. |

`Hero=` (34 uses in each mod) is not an Ares tag: no page of the Ares documentation defines it, and Phobos does not either. It needs a black-box comparison with the real game before anything reads it.

`Foundation.*`, `FoundationOutline.*`, `UC.*`, `EVA.Detected` and the other keys the Gedo test listed as gaps are read now.

## Other unread Ares tags

Not used by either mod, ranked by [`priorities.md`](priorities.md). Each line is one feature family.

1. Veterancy, experience and bounty: `Promote.VeteranType`, `Promote.EliteType`, `Promote.VeteranExperience`, `Promote.EliteExperience`, `Promote.IncludePassengers`, `Culling.*`.
2. Small per-type switches: `ImmuneToBerserk`, `Berserk.ROFMultiplier`, `ImmuneToSaboteurs`, `Cloakable.Deployed`, `Cloakable.Powered`, `CloakHeight`, `Damage.Deployed`, `QuickExit`, `RetargetSelf`, `TypeSelectUseDeploy`, `VoiceAirstrikeAbort`, `Debris.Chance`, `HoverSound`, `AutoRepel`, `PlayerAutoRepel`, `TakeVehicle`, `Temporal.WarpAway`, `Assaulter.Level`, `Bunker.Raidable`, `CanBeOccupiedBy`, `Carryall.Allowed`, `Carryall.SizeLimit`.
3. Weapons and warheads: `IvanBomb.DeathBomb`, `IvanBomb.DeathBombOnAllies`, `IvanBomb.CanDetonateDeathBomb`, `IvanBomb.FlickerRate`, `Beam.IsHouseColor`, `Wave.IsHouseColor`, `Wave.IsLaser`, `Bolt.ParticleSystem`, `PreImpactAnim.Moves`, `RelativeDamage.Terrain`, `DamageAirConsiderBridges`, `BridgeAbsoluteDestroyer`, `IonCannon.*`, `SolidLevel`.
4. Superweapons: `SW.AnimationVisibility`, `HunterSeeker.AscentSpeed`, `HunterSeeker.DescentSpeed`, `HunterSeeker.DescendProximity`, `HunterSeeker.DetonateProximity`, `HunterSeeker.EmergeSpeed`, `DropPodMinimum`, `DropPodMaximum`, `DropPodTypes`.
5. Buildings: `Rubble.Destroyed.*`, `Rubble.Intact.*`, `Degrade.*`, `FactoryPlant.Multiplier`, `Factory.ExplicitOnly`, `FactoryOwners.Permanent`, `SpyEffect.KeepRadar`, `SpyEffect.SabotageDelay`, `SpyEffect.SuperWeapon`, `SpyEffect.SuperWeaponPermanent`, `IsTrench`, `RepairTrench`, `UnitsUnsellable`, `TogglePowerDelay`, `Money.DrainAmount`, `Money.DrainDelay`, `DeactivateDimEMP`, `DeactivateDimOperator`, `DeactivateDimPowered`, `ReturnStructures`.
6. Harvesters and storage: `Harvester.KickDelay`, `Harvester.LongScan`, `Harvester.ShortScan`, `Harvester.ScanCorrection`, `Harvester.TooFarDistance`, `Message.SilosNeeded`, `EVA_SilosNeeded`.
7. Tiberium: `TiberiumDamageEnabled`, `TiberiumHealEnabled`, `TiberiumRemains`, `TiberiumSpill`, `TiberiumExplosiveAnim`, `TiberiumExplosiveWarhead`, `ExplosionDamage`, `ExplosionWarhead`, `OverlayExplodeThreshold`, `Heal.*`.
8. Spotlights and lights: `Spotlight.AttachedTo`, `Spotlight.Disable*`, `DiskLaserAnimEnabled`, `DamageSparks`, `DamageSparksParticleSystems`, `DamageSmokeParticleSystems`, `SpawnsParticle.RangeMinimum`, `SpawnsParticle.RangeMaximum`.
9. Multiplayer start and AI: `StartInMultiplayer.Types`, `StartInMultiplayer.WithConst`, `StartInMultiplayerUnitCost`, `AIRandomSelectionWeight`, `RandomSelectionWeight`, `AllowMultiEngineer`, `BuiltAt`, `ClonedAs`.
10. Interface: `CameoPalette`, `SidebarPalette`, `Color.*`, `DialogBackground.*`, `GraphicalText.*`, `Message.Color`, `Campaign*` list keys, `ShowDebugCampaigns`, `ShowSummary`, `YuriLoad`, `SensorArray.Warn`, `StealthSpeakDelay`, `SubterraneanSpeakDelay`, `EVA_CloakedUnitDetected`, `EVA_SubterraneanUnitDetected`, `InfantryElectrocuted`, `AnimLength`.

The remaining unread names (`AllowHiResModes`, `DirectX.Force`, `ares.csf`, `debug.log`, `except.txt`, `FA2Ext.dll`) are files, obsolete settings or launcher options with no game rule to implement.

## Behaviour changes without a tag

None of the [`ares-bugfixes.md`](ares-bugfixes.md) items has been checked against the engine one by one yet; that list still says none is implemented, which is no longer true for several (Ares secret lab draws, for one). Checking each item is its own task.

Done in this work: `secretlabboonweighting` and `toomanysecretlabs` (each lab draws uniformly and independently) and `buildablesecretlabs` (a lab built in play draws an item its builder could not build), under Ares rules only.

## Done

| Commit subject | Tags | Tests | State |
|---|---|---|---|
| Add a tag progress scanner and tick the Ares tags the engine reads | - | `tools/tests/test_tag_progress.py` | tested |
| Read Ares BuildTime.Speed, BuildTime.Cost and the low power keys | `BuildTime.Speed`, `BuildTime.Cost`, `BuildTime.LowPowerPenalty`, `BuildTime.MinLowPower`, `BuildTime.MaxLowPower` | `tests/productionrules`, `ares-build-time-keys.txt` | not built |
| Read Ares VehicleThief.KillPilots | `VehicleThief.KillPilots` | `tests/objectkeyrules`, `vehicle-thief-kill-pilots.txt` | not built |
| Draw tech secret lab items as Ares does under Ares rules | `SecretLab.PossibleBoons`, `SecretLab.GenerateOnCapture`, `SecretLab.RequiredHouses`, `SecretLab.ForbiddenHouses` | `ares-secret-lab.txt` | not built |
| Read Ares DigIn, DigOut, DigInSound and DigOutSound | `DigIn`, `DigOut`, `DigInSound`, `DigOutSound` | `ares-dig-keys.txt` | not built |

## Not yet built or tested

Builds and game runs were paused while these commits were written. Each needs a build, its unit tests, its autotest run and a recorded regress log; the autotest scripts' cells and frames are unverified. The save revision is 155 from the first of them.
