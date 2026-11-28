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
| Used by Mental Omega or Gedo Edition | 472 | 441 (93.4%) | 470 (99.6%) |
| All tag names in `tools/data/ares.txt` | 801 | 580 (72.4%) | 644 (80.4%) |
| Rows of `ares-tags.md` with a tick | 1107 | 119 before the ticks were refreshed, 650 after | 720 |

The figures under "Read now" count the commits listed under [Not yet built or tested](#not-yet-built-or-tested).

## Unread tags that Mental Omega or Gedo Edition use

| Tags | Uses (MO, Gedo) | Size | Notes |
|---|---|---|---|
| `DebugKeysEnabled` ([GlobalControls]) | 1, 1 | medium | Turns the Ares debug hotkeys off. The engine has none of those hotkeys yet (AI Control, Dump Types, Map Snapshot, Dump AI Base Plan), so the key has nothing to switch. |
| `InfantryHeal` ([MouseCursors] name) | 1, 1 | small | Named cursor over allied infantry that can be healed. The heal action shows the disallowed cursor today; which cursor the real game shows needs a black-box check first. |

`Hero=` (34 uses in each mod) is not an Ares tag: no page of the Ares documentation defines it, and Phobos does not either. It needs a black-box comparison with the real game before anything reads it.

`Foundation.*`, `FoundationOutline.*`, `UC.*`, `EVA.Detected` and the `Missile.*` flight keys were already read; the scanner missed the `Missile.*` keys because the source builds their names from a `"Missile."` prefix, which it now follows.

## Parts of done features still missing

- Prism forwarding: `PrismForwarding.Intensity` is read from the firing tower for every beam of its network, and each beam's gain counts the longest chain behind the tower that draws it. Both are our reading of the Ares page and need a black-box check.
- Culling: the health is checked before the hit lands, as the stock squid checks it; whether Ares checks a conventional hit before or after its damage needs a black-box check.
- Promotion types: only the locomotor and the passenger space are checked before a change. The other Ares refusals (an infantryman in a full transport, a gained temporal, mind control or parasite weapon) are not, and prerequisites are not checked again after a change.

## Other unread Ares tags

Not used by either mod, ranked by [`priorities.md`](priorities.md). Each line is one feature family.

1. Small per-type switches: `ImmuneToSaboteurs`, `Cloakable.Deployed`, `Cloakable.Powered`, `CloakHeight`, `Damage.Deployed`, `QuickExit`, `RetargetSelf`, `TypeSelectUseDeploy`, `VoiceAirstrikeAbort`, `Debris.Chance`, `HoverSound`, `AutoRepel`, `PlayerAutoRepel`, `TakeVehicle`, `Temporal.WarpAway`, `Assaulter.Level`, `Bunker.Raidable`, `CanBeOccupiedBy`, `Carryall.Allowed`, `Carryall.SizeLimit`.
2. Weapons and warheads: `IvanBomb.DeathBomb`, `IvanBomb.DeathBombOnAllies`, `IvanBomb.CanDetonateDeathBomb`, `IvanBomb.FlickerRate`, `Wave.IsHouseColor`, `Wave.IsLaser`, `Bolt.ParticleSystem`, `PreImpactAnim.Moves`, `RelativeDamage.Terrain`, `DamageAirConsiderBridges`, `BridgeAbsoluteDestroyer`, `IonCannon.*`, `SolidLevel`.
3. Superweapons: `SW.AnimationVisibility`, `HunterSeeker.AscentSpeed`, `HunterSeeker.DescentSpeed`, `HunterSeeker.DescendProximity`, `HunterSeeker.DetonateProximity`, `HunterSeeker.EmergeSpeed`, `DropPodMinimum`, `DropPodMaximum`, `DropPodTypes`.
4. Buildings: `Rubble.Destroyed.*`, `Rubble.Intact.*`, `Degrade.*`, `FactoryPlant.Multiplier`, `Factory.ExplicitOnly`, `FactoryOwners.Permanent`, `SpyEffect.KeepRadar`, `SpyEffect.SabotageDelay`, `SpyEffect.SuperWeapon`, `SpyEffect.SuperWeaponPermanent`, `IsTrench`, `RepairTrench`, `UnitsUnsellable`, `TogglePowerDelay`, `Money.DrainAmount`, `Money.DrainDelay`, `DeactivateDimEMP`, `DeactivateDimOperator`, `DeactivateDimPowered`, `ReturnStructures`.
5. Harvesters: `Harvester.KickDelay`, `Harvester.LongScan`, `Harvester.ShortScan`, `Harvester.ScanCorrection`, `Harvester.TooFarDistance`.
6. Tiberium: `TiberiumDamageEnabled`, `TiberiumHealEnabled`, `TiberiumRemains`, `TiberiumSpill`, `TiberiumExplosiveAnim`, `TiberiumExplosiveWarhead`, `ExplosionDamage`, `ExplosionWarhead`, `OverlayExplodeThreshold`, `Heal.*`.
7. Spotlights and lights: `Spotlight.AttachedTo`, `Spotlight.Disable*`, `DiskLaserAnimEnabled`, `DamageSparks`, `DamageSparksParticleSystems`, `DamageSmokeParticleSystems`, `SpawnsParticle.RangeMinimum`, `SpawnsParticle.RangeMaximum`.
8. Multiplayer start and AI: `StartInMultiplayer.Types`, `StartInMultiplayer.WithConst`, `StartInMultiplayerUnitCost`, `AIRandomSelectionWeight`, `RandomSelectionWeight`, `AllowMultiEngineer`, `BuiltAt`, `ClonedAs`.
9. Interface: `CameoPalette`, `SidebarPalette`, `Color.*`, `DialogBackground.*`, `GraphicalText.*`, `Message.Color`, `Campaign*` list keys, `ShowDebugCampaigns`, `ShowSummary`, `YuriLoad`, `SensorArray.Warn`, `StealthSpeakDelay`, `SubterraneanSpeakDelay`, `EVA_CloakedUnitDetected`, `EVA_SubterraneanUnitDetected`, `InfantryElectrocuted`, `AnimLength`.

The remaining unread names (`AllowHiResModes`, `DirectX.Force`, `ares.csf`, `debug.log`, `except.txt`, `FA2Ext.dll`, and `PrismForwarding.MyHeight`, which Ares 3.0 removed) are files, obsolete settings or launcher options with no game rule to implement.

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
| Read the Ares campaign score themes and transition shape per side | `CampaignScore.OverParTheme`, `CampaignScore.UnderParTheme`, `CampaignScore.Transition` | `ares-campaign-score.txt` | not built |
| Read Ares DockUnloadCell and DockUnloadFacing | `DockUnloadCell`, `DockUnloadFacing` | `ares-dock-unload.txt` | not built |
| Count keys built from a literal prefix as read in the tag scanner | - | `tools/tests/test_tag_progress.py` | tested |
| Read the Ares AI.BaseDefenses and AI.BaseDefenseCounts side keys | `AI.BaseDefenses`, `AI.BaseDefenseCounts` | `ares-ai-base-defenses.txt` | not built |
| Add Ares tunnel networks shared by a house's entrances | `Tunnel`, `[TunnelTypes]`, `Passengers`, `MaxSize` | `tests/tunnelnet`, `ares-tunnels.txt` | not built |
| Store refinery ore for silos with Ares Refinery.UseStorage | `Refinery.UseStorage`, `Message.SilosNeeded`, `EVA_SilosNeeded` | `ares-refinery-storage.txt` | not built |
| Add Ares prism forwarding networks under Ares rules | `PrismForwarding` and eleven `PrismForwarding.*` keys | `tests/prismrules`, `ares-prism-forwarding.txt` | not built |
| Include the headers the secret lab and prism files use | - | - | not built |
| Catalog the prism forwarding and tunnel network reads | - | `manage.py update` | update passes; `check` not run |
| Tick the Ares tags the tunnel, prism and storage work reads | - | - | done |
| Update the Ares progress page for the tunnel, prism and storage work | - | - | done |
| Read Ares prism Intensity, AlternateFLH beams and bolt or rad support | `PrismForwarding.Intensity`, `AlternateFLH0`/`AlternateFLH1` as beam origins, `Overpowerable` on firing towers, bolt and radiation support weapons | `tests/prismrules`, `ares-prism-forwarding.txt` | not built |
| Read the Ares Culling thresholds and cull on any weapon under Ares rules | `Culling.RookieBelowHealth`, `Culling.VeteranBelowHealth`, `Culling.EliteBelowHealth`, `Culling.Chance`, `Culling.RookieChance`, `Culling.VeteranChance`, `Culling.EliteChance` | `tests/objectkeyrules`, `ares-culling.txt` | not built |
| Change type on promotion with Ares Promote.VeteranType and EliteType | `Promote.VeteranType`, `Promote.EliteType`, `Promote.VeteranExperience`, `Promote.EliteExperience` | `ares-promote-types.txt` | not built |
| Give passengers the transport's rank with Ares Promote.IncludePassengers | `Promote.IncludePassengers` | `ares-promote-passengers.txt` | not built |
| Read Ares ImmuneToBerserk and Berserk.ROFMultiplier | `ImmuneToBerserk`, `Berserk.ROFMultiplier` | `ares-berserk-keys.txt` | not built |
| Draw radiation beams in the house colour with Ares Beam.IsHouseColor | `Beam.IsHouseColor` | `ares-beam-house-color.txt` (window shots) | not built |

## Not yet built or tested

Builds and game runs were paused while the commits marked "not built" above were written. Each needs a build, its unit tests, its autotest run and a recorded regress log; the autotest scripts' cells and frames are unverified. The save revision is 155 from the first of them; the later commits add saved members within that revision. The stock-sensitive changes to check first are the giant squid's culling, now through `TechnoClass::Is_Culled_By` with defaults that must give the stock result and no random draw, the berserk reload time, now through `Berserk.ROFMultiplier` with the `[CombatDamage]` fallback, and the promotion rank check, which now stores the rank after any `Promote.*Experience`.
