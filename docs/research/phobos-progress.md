# Phobos support progress

This page ranks the Phobos tags that Mental Omega 3.3.6 (MO) and the Gedo Edition overlay (Gedo) use and that the engine does not read yet, and records what is done. [`phobos-tags.md`](phobos-tags.md) owns the full table; a tick there marks a tag the engine reads.

## How the list was made

[`tools/mod_scan.py`](tools/mod_scan.py) with `--list-unknown` was run on `game/Mods/MentalOmega` and `game/Mods/GedoEdition`. A second pass matched every row of `phobos-tags.md` against the sections that use it: a key counts for a row only in a section of the row's kind, found from the rules lists (`[BuildingTypes]` and the like), the `Projectile=`, `Warhead=` and weapon keys, and the art sections of those types. It also read the loose maps in each folder (790 in MO, 1206 in Gedo, most of them Gedo community maps) and Gedo's `uimd.ini`. Stock keys that Phobos only extends to another kind of section, such as `Power` or `FireUp`, are counted only where they appear in that other kind; MO and Gedo use them in their stock meaning, so they are left out.

The ticks in `phobos-tags.md` were checked against the code on 2026-11-28: 20 rows that the engine already read had no tick (among them `AirburstSpread`, `BallisticScatter.Min` and `.Max`, `Strafing.Shots`, `SpyEffect.Custom`, `LowSelectionPriority`, the animation `Weapon` and `Damage.Delay`, and the `Insignia.<rank>` and `InsigniaFrame.<rank>` keys), and no ticked row was unread.

## Coverage

| | Branch start | Now |
|---|---|---|
| Phobos tags MO or Gedo use (rules, art, maps, `uimd.ini`) | 27 of 106 read (25%) | 98 of 106 (92%) |
| Of those, in MO and Gedo rules and art, not maps or `uimd.ini` | 18 of 51 read (35%) | 46 of 51 (90%) |
| All rows of `phobos-tags.md` | 41 of 2204 ticked; 61 after the tick check (2.8%) | 611 of 2205 (27.7%) |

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
| Warhead-launched superweapons | `LaunchSW`, `LaunchSW.RealLaunch`, `LaunchSW.IgnoreInhibitors`, `LaunchSW.IgnoreDesignators` | autotest `phobos-launch-sw` | not yet |
| Ground line of fire | `SubjectToGround` | autotest `phobos-subject-to-ground` | not yet |
| Anim-to-unit | all 15 `CreateUnit.*` keys | autotest `phobos-create-unit` | not yet |
| Combat alerts | all 17 `CombatAlert.*` keys | autotest `phobos-combat-alert` | not yet |
| Transport unloading | `NoQueueUpToUnload`, `AmphibiousUnload` (`[General]` and vehicle types) | autotests `phobos-unload`, `phobos-unload-amphibious` | not yet |
| Superweapon sidebar | `SuperWeaponSidebar` and `.Pyramid`, `.Interval`, `.LeftOffset`, `.CameoHeight`, `.Max`, `.MaxColumns` (`uimd.ini` `[Sidebar]`), `SuperWeaponSidebar.AllowByDefault`, `SuperWeaponSidebarKeysEnabled`, `ToggleSuperWeaponSidebarKeyEnabled`, the Side `.OnPCX`, `.OffPCX`, `.TopPCX`, `.CenterPCX`, `.BottomPCX`, the superweapon `SuperWeaponSidebar.Allow`, `.PriorityHouses`, `.RequiredHouses` | unit `superbarlayout`; autotests `phobos-superweapon-sidebar`, `phobos-superweapon-sidebar-off` | not yet |
| Sidebar counters | `PowerDelta.Show`, `.ConditionYellow`, `.ConditionRed`, `HarvesterCounter.Show`, `.Label`, `.ConditionYellow`, `.ConditionRed` (`uimd.ini` `[Sidebar]`) | autotest `phobos-sidebar-counters` | not yet |
| Sidebar order | `CameoPriority` (type and superweapon), `SortCameoByName` | autotest `phobos-cameo-priority` | not yet |
| Extra warheads | `ExtraWarheads`, `.DamageOverrides`, `.DetonationChances`, `.FullDetonation`, `.RollChances`, `.RandomWeights<n>` | unit `phobosrules`; autotest `phobos-extra-warheads` | not yet |
| Mind control enhancements | `MultiMindControl.ReleaseVictim`, `MindControl.IgnoreSize`, `MindControlLink.VisibleToHouse` (type and `[General]`), `MindControlSize`, `MindControlRangeLimit` | unit `phobosrules`; autotest `phobos-mind-control` | not yet |
| Type-select of structures | `BuildingTypeSelectable` (`[General]`) | autotests `phobos-building-typeselect`, `typeselect-structures` | not yet |
| Structure queue | `BuildingProductionQueue` (`[General]`) | autotest `phobos-building-queue` | not yet |
| Shields, first part | `ShieldType`, `[ShieldTypes]` and 34 shield type keys, 16 warhead `Shield.*` keys, `[CombatDamage]` `ShieldApplyArmorMult` (see [Shields design](#shields-design)) | unit `phobosrules`; autotests `phobos-shields`, `phobos-shield-targeting` | not yet |
| Laser trails | `[LaserTrailTypes]` and the type keys `DrawType`, `Color`, `IsHouseColor`, `Thickness`, `FadeDuration`, `SegmentLength`, `IgnoreVertical`, `IsIntense`, `CloakVisible`, `CloakVisible.DetectedOnly`; art `LaserTrail<n>.Type`, `.FLH`, `.IsOnTurret`; projectile art `LaserTrail.Types` | unit `phobosrules`; autotest `phobos-laser-trails` | not yet |
| Projectile interception | `Interceptor` and its 18 `Interceptor.*` keys, `Interceptable`, `Interceptable.DeleteOnIntercept`, `.WeaponOverride`, and the `[CombatDamage]` defaults `ProjectileInterceptable`, `Interceptor.GuardRange.IsCylindrical`, `Interceptor.ApplyFirepowerMult` | unit `phobosrules`; autotest `phobos-interception` | not yet |
| Critical hits | the 16 warhead `Crit.*` keys and their four `[CombatDamage]` defaults, `ImmuneToCrit` (type and shield type), `VeteranCritChance` (type and `[General]`), the `CRITIMMUNE` and `CRITCHANCE` abilities | unit `phobosrules`; autotest `phobos-critical-hits` | not yet |
| Attached effects, phase 1 | `[AttachEffectTypes]` and 54 effect type keys, the techno type `AttachEffect.AttachTypes`, `.DurationOverrides`, `.Delays`, `.InitialDelays`, `.RecreationDelays`, the 11 weapon and 11 warhead `AttachEffect.*` keys, `[General]` `AttachEffect.ReplaceLongerDuration`; critical hit chances take the firer's effects | unit `phobosrules`; autotest `phobos-attached-effects` | not yet |
| Attached effects, phase 2 | the 15 weapon `AttachEffect.Required*`, `.Disallowed*`, `.CheckOnFirer`, `.IgnoreFromSameSource` and `.SameSourceOnly` keys; `RevengeWeapon`, `.AffectsHouse` and `.AffectsHouses` (techno type and effect type), `.UseInvokerAsOwner`; the 10 `ReflectDamage*` keys; warhead `SuppressRevengeWeapons`, `.Types`, `SuppressReflectDamage`, `.Types`, `.Groups`; the 8 remaining `DiscardOn.*` settings and their 3 `[General]` defaults, so every `DiscardOn` condition works | unit `phobosrules`; autotest `phobos-attached-effects-2` | not yet |
| Shields, later part | the shield type keys `ConditionYellow`, `ConditionRed`, `BracketDelta`, `Pips`, `Pips.Building`, `Pips.Background`, `Pips.Building.Empty`, `Pips.HideIfNoStrength`, `IdleAnim` with its condition and `Damaged` forms, `IdleAnim.OfflineAction`, `.TemporalAction`, `AllowTransfer`, `.Convert` and `Tint.*`; the `[AudioVisual]` keys `Shield.ConditionYellow`, `.ConditionRed`, `Pips.Shield`, `.Building`, `.Background` and `.Building.Empty`; the 20 warhead `Shield.Respawn.*` and `Shield.SelfHealing.*` keys and the 7 attach and remove keys; the strength bar, the tint, the idle animation, the transfer over deploy, undeploy and conversion, and `Immune=yes` | unit `phobosrules`; autotests `phobos-shield-drawing`, `phobos-shield-warheads` | not yet |
| Attached effects, phase 3 | the effect type keys `Tint.Color`, `.Intensity`, `.VisibleToHouses`, `.Cumulative`, `CumulativeAnimations`, `.RestartOnChange`, `.CountIncrement`, `Animation.HideIfAttachedWith`, `Animation.DrawOffset<n>` with `.RequiredTypes`, `AllowTransfer` and `.Convert`; effect transfer over deploy and undeploy and the change of type; the open-topped `OpenTopped.UseTransportRangeModifiers` and `.CheckTransportDisableWeapons` (type and `[General]`); `Animation.OfflineAction` and `.TemporalAction` now also pause and warp the animation | unit `phobosrules`; autotest `phobos-effect-drawing` | not yet |
| Country effects and effect trails | the country `AttachEffect.AttachTypes`, `.DurationOverrides`, `.Delays`, `.InitialDelays`, `.RecreationDelays`, `.AttachOnOwnerChange`, `[General]` `AttachEffects.AttachOnOwnerChange`; the effect type `LaserTrail.Type`; shrapnel now tests `CanTarget`, `CanTargetHouses` and the effect requirements | autotest `phobos-country-effects` | not yet |
| Split retarget of the firer | `RetargetSelf` (also Ares), `RetargetSelf.Probability` (projectile) | autotest `phobos-retarget-self` | not yet |
| Forced weapon choices | the 20 techno type `ForceWeapon.*` and `ForceAAWeapon.*` keys and the 3 `[General]` defaults; differences are on the manual's forced weapons page | unit `phobosrules`; autotest `phobos-force-weapon` | not yet |
| Airburst and split targeting | the 12 projectile `Splits.*`, `Airburst.*` and `AirburstWeapon.*` keys and their 6 `[CombatDamage]` defaults; `AirburstWeapon.UseFiringEffects`, `.HeadToTarget` and `.RadialFireSegments` are left (firing effects and launch direction need screenshots and a comparison) | unit `projectilerules`; autotest `phobos-airburst-keys` | not yet |
| Exploding transports | the parity fix above and `Explodes.KillPassengers` (techno type and `[General]`) | regress `ivan-ifv-suicide` | not yet |
| Passenger deletion | 15 of the 16 `PassengerDeletion.*` techno type keys; `DisplaySoylentOffset` is left (drawing) | unit `phobosrules`; autotest `phobos-passenger-deletion` | not yet |
| Floating credit text | `TransactMoney` and `TransactMoney.Display`, `.Display.AtFirer`, `.Display.Houses`, `.Display.Offset` (warhead); `LaunchSW.DisplayMoney`, `.Houses`, `.Offset` (warhead); `DisplayIncome`, `.Delay`, `.Houses`, `.AllowAI` (`[AudioVisual]`), `DisplayIncome`, `.Delay`, `.Houses`, `.Offset` (building type); `DrainMoneyDisplay`, `.Houses`, `.OnTarget`, `.OnTarget.UseDisplayIncome` (`[AudioVisual]`), `DrainMoneyDisplay`, `.Houses`, `.Offset`, `.OnTarget`, `.OnTarget.UseDisplayIncome` (techno type); `PassengerDeletion.DisplaySoylentOffset` | autotests `phobos-floating-text`, `phobos-floating-income`, `phobos-passenger-deletion` | not yet |
| Attack-move keys | `AttackMove.Aggressive`, `.UpdateTarget`, `AIAttackMoveTargetingDelay`, `PlayerAttackMoveTargetingDelay` (techno type and `[General]`), `AttackMove.Follow`, `.Follow.IncludeAir`, `.Follow.IfMindControlIsFull` (techno type), `AttackMove.IgnoreWeaponCheck` (`[General]`) | autotest `phobos-attackmove` | yes |

None of these commits has been compiled yet, and no unit test or autotest has run; the autotests have no recorded logs under `regress/` yet.

The save revision went from 154 to 155 with the first feature of the first batch, from 155 to 156 for the second batch (from `BuildingTypeSelectable` on), from 156 to 157 for the third (laser trails and interception), to 158 with critical hits, and to 159 with attached effects; later features of a batch add to its revision.

The commit that reads `BuildingTypeSelectable` uses a rules member that the next commit (`BuildingProductionQueue`) declares, so only the pair compiles. The commit before them changes stock behaviour: the type-select key no longer selects structures that do not undeploy, as in Yuri's Revenge. It is a parity fix that the Phobos key builds on, and can be dropped on its own if the old behaviour should stay.

Autotest steps added for these tests: `firelog 1` logs each projectile's firing frame, burst index and starting point, `lasers` logs the colour mode and thickness of every laser on the map, `radial` whether the player sees a structure's radial indicator, and `canmove` whether an object takes the player's move orders.

Known differences from Phobos:

- AutoDeath checks each object in its own AI pass; Phobos checks the existence and power conditions once per type and owner, so an object can end one frame earlier or later.
- AutoDeath checks passengers only once they have been on the map; garrison occupants are not checked.
- `CanTarget` does not switch Gattling stages or the weapons of multi-turret objects.
- `RadialIndicatorVisibility` changes nothing until a mod sets it. Phobos defaults it to `allies`, which would show allied structures' rings in stock games; the owner always sees the ring.
- `MindControlLink.VisibleToHouse` has no autotest, since the links are only drawn.
- The shots of an `AirburstWeapon` that bursts over cells set off that weapon's `ExtraWarheads`; Phobos sets off none for any `AirburstWeapon`. The bomblets of a `Splits=yes` projectile set off none, as in Phobos.
- `CameoPriority` and `SortCameoByName` apply to Yuri's Revenge's order only, not to `UseCameoSortOrder=yes`.
- Laser trails draw only the `laser` draw type; `ebolt` and `radbeam` trails draw nothing. `DropPodOnly`, `IsHideable` and voxel animation trails are not read. A trail takes its house colour as it draws, not once when it is made. Trails are not saved, so a loaded game starts them fresh.
- An interceptor looks for a projectile on frames set by its object number; Phobos staggers the looks with a random number, which this engine avoids so stock games make no extra random rolls. A projectile without a firing house counts as an enemy's. A `CellSpread` interceptor shot does not hit itself. Shooting down a projectile does nothing to the passengers or spawns a Phobos limbo launch would carry.
- Critical hits come only from projectile bursts. Phobos also deals them from blast damage without a projectile (its `MapClass::DamageArea` hook), and when `ApplyPerTargetEffectsOnDetonate=no` from each hit an object takes; neither key nor path is here.
- Critical hit targets in a `CellSpread` are every object whose centre is within the spread, in three dimensions; Phobos collects them cell by cell, which can differ for large structures at the edge.
- `Crit.ExtraDamage.ApplyFirepowerMult` takes the firer's firepower when the projectile bursts; Phobos stores it when the shot is fired.
- `Crit.ActiveChanceAnims` makes a random roll only with more than one animation listed.
- `Crit.AnimList.PickRandom` and `.CreateAll` do not fall back to `AnimList.PickRandom` and `AnimList.CreateAll`, which this engine does not read.
- Attached effects on an object's own type are attached on its first AI frame, so a passenger or a unit made inside a factory gets them when it first leaves; Phobos attaches them when the object is made.
- Attached effect counts and multipliers are worked out when they are read; Phobos keeps them in a cache it refreshes on attach, expiry and power changes, so an effect that waits on `Powered` can differ for a frame.
- `Animation.OfflineAction` and `.TemporalAction` values other than `Hides` leave the animation playing; Phobos pauses it or shows it as under a temporal weapon.
- `ArmorMultiplier.Chance` and the restricted armor roll of `Duration.ApplyArmorMultOnTarget` roll only below 1; Phobos rolls for every limited effect.
- Discard conditions are tested each time they are asked; Phobos keeps the answer for the rest of the frame, so a condition that starts to hold in the middle of a frame can end an effect one frame earlier here.
- A non-immediate `DiscardOn=sequence` effect notes the infantryman's sequence on every frame. Phobos notes it only when its test reaches the sequence check, so a recreated effect there can be discarded again at once.
- `DiscardOn.LandTypes` reads every listed land type. Phobos's parser takes the first name for every entry, so only the first listed type works there.
- `DiscardOn.Sequences` also takes this engine's `Struggle` sequence.
- The types of `AttachEffect.RequiredGroups` and `.DisallowedGroups` take count entries in the order the types are defined; Phobos orders them by memory address.
- A secondary weapon whose effect requirements fail with `AttachEffect.CheckOnFirer` leaves a ground target to the primary; Phobos tests only the primary for a ground target and then refuses the shot.
- Shrapnel targets are tested with `CanTarget`, `CanTargetHouses` and the effect requirements, as in Phobos, but not with `CanTarget.MinHealth`, `.MaxHealth` or `CanTargetVeterancy`, which this engine does not read. Neither engine tests effect requirements on the cell an `AreaFire` weapon strikes.
- A country's effects are not taken over by a `ParentCountry` country, since Phobos keeps them outside the Ares country data.
- An effect's laser trail goes after the object type's own trails; when an effect ends, the later effect trails move up one place, which changes nothing drawn because they all start at the centre.
- `ReflectDamage.Chance` rolls only below 1; Phobos rolls on every hit.
- Reflected damage and revenge weapons need an attacking object that has not been removed from the game; Phobos does not test this.
- Revenge weapons go off after the death weapon and before the Ivan bomb; Phobos fires them from gamemd's death code (0x702672).
- `DiscardOn.OwnerChange.HumanToComputer` and `.ComputerToHuman` follow the `AutoDeath.OnOwnerChange` rule: both on, any change; one on, only that direction. `IgnoreRevertOnExit` is not read.
- `DiscardOn=entry` effects fire their discard `ExpireWeapon` as the object leaves the map, except while a scenario is set up or cleared.
- `EffectsRequireVerses` defaults to yes here (Ares); Phobos defaults it to no, so a warhead with a 0% `Verses` attaches nothing and deals no critical hits unless the mod sets `EffectsRequireVerses=no`.
- A warhead deals critical hits only with a `Crit.ExtraDamage` above 0, a `Crit.Warhead` or a critical hit animation list, as Phobos's `CanCrit` decides; before this a `Crit.Chance` alone rolled.
- `DiscardOn.Health.BelowPercent=-1`, the default, never passes, as in the Phobos source; the Phobos documentation says -1 leaves the bound open.
- The Phobos source in `ref/Phobos` predates `Animation.DrawOffset<n>`, `Tint.Cumulative` and `CumulativeAnimations.CountIncrement`; their rules here follow the documentation: the first draw offset whose required types are all active applies, `Tint.Cumulative=no` makes a cumulative type tint once, and the list index is the instance count less one, divided by the increment.
- The animation of a cumulative type is held by the instance with the most time left, and hands over to another when that ends; a new instance does not take it, as it can in Phobos while the old holder is still counting.
- A moved effect keeps its duration and delays and is not attached again with the new object's own parameters; Phobos builds the new instance from its attach parameters and copies the state over.
- `OpenTopped.UseTransportRangeModifiers` replaces the passenger's range modifiers with the transport's for every weapon of the passenger.
- Floating credit text (`Add_Flying_Money`, `code/flyingtext.cpp`) shows to the local player only, as in Phobos, with the green and red colour schemes and a `+$` or `-$` prefix; Phobos takes the prefix from `CostLabel`, which this engine does not read. It is not saved, so a loaded game drops the texts on screen and the income not yet shown. `DisplayIncome` income comes from harvester unloads, slave returns, grinding, a unit sold at a repair bay and cash a spy steals; building `ProduceCashAmount` income keeps its Ares `ProduceCashDisplay` text, since Phobos does not route it through `DisplayIncome`. `TransactMoney` runs for projectile bursts only, like `LaunchSW`. `DrainMoneyDisplay` changes the text only: Phobos also lets a type set `DrainMoneyFrameDelay`, `DrainMoneyAmount` and `DrainAnimationType`, which this engine does not read. `TiberiumEater.Display` and the Phobos damage number hotkey are not read: the engine has neither the `TiberiumEater` keys nor floating damage numbers (Phobos's `DisplayDamageNumbers`, drawn for hits on objects, shields and intercepted projectiles), which they need.
- The attack-move keys apply to the engine's attack-move, which runs as gamemd's mega mission over the Move and Attack missions (`FootClass::Update_Attack_Move` and the functions beside it in `code/attackmove.cpp`, from gamemd 0x4DF0E0 to 0x4DF4B0). A unit counts as attack-moving while its `MegaMission` is set. Differences from Phobos: the `Follow` leader search walks every techno, not the cells in range, so of two leaders at the same distance a different one can be picked. Phobos's hook at 0x4DF3A6 also sends a unit whose mission has become neither Attack nor Move on with its order; we leave that part out, as it would change stock play. Phobos's fix that a stop order ends an attack-move (0x4C75DA) is in, because without it the next idle mode carries the order on. With `AttackMove.IgnoreWeaponCheck`, an unarmed unit takes the order as an armed one does. `ApproachTarget.StopWhenInRange` and `ApproachTarget.PursuitTarget`, with their aliases `AttackMove.StopWhenTargetAcquired` and `AttackMove.PursuitTarget` (the newer name wins when both are set), are read in `[General]` (the stop key only) and on techno types. They act in `FootClass::Approach_Target`: Phobos's hook at 0x4D5A34 becomes `Approach_Target_Stop_When_In_Range`, run when the function ends past its early returns, which drops the destination of a moving object whose target is in range; the hook at 0x4D57EA becomes the pursuit step, which sends the object to the target itself unless the target is in range and the stop key is on. We leave out Phobos's hooks at 0x4D5FBD and 0x4D6874, which change how the search for an approach spot starts and steps (a minimum-range search); they are a separate Phobos change. Saves hold the new fields, so `code/savever.h` is at 175.

Findings outside the Phobos keys:

- Gedo's laser trail art (`[SMELMISL]`) is not set on any projectile, so laser trails change nothing in Gedo yet; the art keys are read, so a mod that sets `LaserTrail.Types` gets them.
- `NoQueueUpToEnter`, `NoQueueUpToEnter.BoardDistance` and `AmphibiousEnter` (on in Gedo's `[General]`) are read for vehicle transports. A passenger in the enter mission boards at once when it is within the board distance of the transport in `FootClass::Try_Quick_Boarding`, called from `FootClass::AI`; it applies the refusals of Phobos's `CanEnterNow` that the radio check lacks (bridge, deactivated, mind controlled, water without `AmphibiousEnter`), and a passenger with no destination is sent to the transport. The water check is the gamemd one, which stock rules also get: in the docking case of `UnitClass::Receive_Message` (gamemd 0x7377D8), an idle transport that stands where the passenger cannot walk (a different movement zone) or on a water cell drives to the passenger and answers `RADIO_DOCKING`. With `AmphibiousEnter` it does not drive off for a water cell, and `FootClass::Do_MISSION_ENTER` keeps the passenger linked while the transport answers with the docking message (Phobos's `FootClass_Mission_Enter_CheckLink`), which Phobos does for every transport and we do only when `NoQueueUpToEnter` or `AmphibiousEnter` is on, so stock rules hang up as gamemd does. Tests: `phobos-enter-noqueue`, `phobos-enter-amphibious`, with the stock pins `transport-enter-queue` and `transport-enter-water`. `NoQueueUpToEnter.Buildings` and `NoQueueUpToUnload.Buildings` are not read: the structures that take soldiers and vehicles in (`Absorbs_Infantry`, `Absorbs_Units`) already do it on arrival with no queue, and Phobos's other building changes there are a cursor action, the enter voice and the bio-reactor mission, which this engine has no counterpart for. The other boarding changes of Phobos, which it applies with no key (a transport on a bridge refuses a passenger on a bridge, passengers wait for a bridge transport), are not ported, since gamemd has none of them. The overlap check of `CanEnterNow` against the passenger that holds the radio link is not needed, because boarding is immediate. `NoQueueUpToUnload` and `AmphibiousUnload` are read for vehicle transports: the engine already cancels an unload that has no cell a foot soldier can cross rather than moving the transport to land as gamemd does (`naval-unload-water`), and `AmphibiousUnload` lets the first passenger's speed type choose those cells.
- `UIDescription` shows only in Phobos extended tooltips, which Gedo leaves off (`ExtendedToolTips=no`), so it changes nothing in Gedo.
- `ExtendedAircraftMissions` is read with `.SmoothMoving`, `.EarlyDescend`, `.RearApproach` and `.UnlandDamage` (per aircraft type and `[General]`), and the engine applies the parts of Phobos's 25 aircraft hooks that its aircraft code has a counterpart for. The engine's aircraft move state machine is the Tiberian Sun one (no arrived-at-cell shortcut, no waypoint token nodes), so the hooks are placed by what they do:
  - `.EarlyDescend` and `.RearApproach` (hooks 0x4CF190 and 0x4CF3D0): in `FlyLocomotionClass::Nearing_Target`, the primary facing and the flight level. `AircraftClass::Rear_Approach_Point` and `Turning_Radius` follow Phobos's formulas. The landing direction is the engine's `Landing_Direction` (the dock's facing in eight steps), not Phobos's `AircraftExt::GetLandingDir`, which also reads the `AircraftDockingDir` keys; those are not ported.
  - `.SmoothMoving` (hooks 0x4168C7 and 0x416A0A): in the fly and land states of `Do_MISSION_MOVE_Normal`. Only the Phobos half that returns to the dock near the destination has a counterpart; the vanilla shortcut it suppresses does not exist here. An aircraft with a queued area guard keeps it.
  - `.UnlandDamage`, the no-crash idle mode and the dock check (hooks 0x414DA8, 0x4179F7 and 0x417B82): `AircraftClass::Update_Without_Dock`, called after the foot update, and `Circle_Without_Dock` at the two crash sites of `Enter_Idle_Mode`. Without a dock, `UnlandDamage` of 0 or more makes the aircraft circle a clear place in an area guard.
  - Guard and area guard (hooks 0x41A5C7, 0x41A96C and 0x41A982): `Extended_Guard` and `Extended_Area_Guard` (at any height, as both hooks in gamemd's area guard run it) with `Hover_Over`, which is Phobos's hover-over-archive formula. The aircraft-only parts of Phobos's `Mission_AreaGuard` that need a team or loaner are skipped by the same tests. A plane that flies in an airstrike (`Airstrike_Caller() != NULL`) is skipped by both, as in Phobos (`pThis->Airstrike`); real strike planes are loaners and were already skipped, so this matters for a plane linked to a strike without being one.
  - Attack-move (hooks 0x6FA68B, 0x4DF3BA, 0x4DF42A and 0x418CD1, and the `CanAttackMove` vtable entry 0x7E290C): the attack-move code in `code/attackmove.cpp`, the attack-move scan in `TechnoClass::AI` and the return-to-base case of `AircraftClass::Do_MISSION_ATTACK`. `AircraftTypeClass::Can_Attack_Move` answers the key, whatever `PreventAttackMove` says. The aircraft flies to the place on Move. Only in the air with ammunition does it scan; a target in range starts an Attack, which it keeps until the attack ends, and with ammunition left it then flies on to the place. Differences: only a move order becomes an attack-move, so an aircraft's attack-move on an object stays a plain attack, which Phobos's attack-move on an object amounts to, as the aircraft never scans then. The hook at 0x418CD1 also sends an aircraft outside a team that ends an attack with ammunition left and still holds an `ArchiveTarget` back to Area Guard over it, in the same return-to-base case.
  - `GreatestThreat` (vtable 0x7E2668): `AircraftClass::Greatest_Threat` adds the weapons' target kinds to the scan of an aircraft with the key, ammunition, no team and not a loaner, so its attack-move, area guard and patrol scans find ground targets; without it an aircraft scan names no target kind and finds nothing.
  - `CanUseWaypoint` (vtable 0x7E2908): planning mode takes any aircraft with the key, also when `AircraftWaypointReload` is off or the aircraft does not rearm at a dock.
  - Not ported: `.FastScramble` (hook 0x4425B6): the helipad branch of `BuildingClass::Destroy_Docked_Objects` is never reached with a docked aircraft, because the structure breaks its radio links before that routine runs (a debug line showed no linked object there, with the key off as well: a docked Harrier flies off when its airfield dies), so aircraft already scramble. Also not ported: the `Mission_Sleep` return, the area-guard event hooks, the `StateUpdate_NoLanding` and `SetArchiveTarget` skip hooks, `IsLandZoneClear`, the `Mission_Enter` not-carryall fix, the `Mission_Attack` planning fix and the stop-event fix, which the keys above did not need. The `MouseOverObject` guard hook (0x7001B0) has nothing to change here: gamemd refuses the Ctrl+Alt guard order on an object to every aircraft and Phobos lifts that with the key, but the engine's `What_Action` already gives it to every aircraft.
  - Tests: `phobos-aircraft-descend`, `-rear`, `-smooth`, `-unland` and `-attackmove`. Gedo's `[General]` key turns every sub-key on at once; that combination is not recorded as one test.

### Stock paths to check after the build

These edits touch code that stock rules run. Each must give the same result as before with stock data; the regress logs under `regress/expected-dev` are the check. Stock rules set no Phobos key, so every row below assumes the defaults.

| Path | Before | After, with stock data |
|---|---|---|
| Object frame start (`TechnoClass::AI`) | Recoil, airstrike planes, then the rest. | `AutoDeath_AI` returns false at once: no type sets `AutoDeath.Behavior`. No random number is drawn. |
| Passenger checks (`Logic`, `AutoDeath_Limbo_AI`) | Not present. | Returns at once: no type read or loaded with `AutoDeath.Behavior` has turned the checks on. |
| Attached effects upkeep (`AttachedEffectsClass::AI`) | Ares effects. | `Phobos.AI` attaches the empty `AttachEffect.AttachTypes` lists of the type and the country once, sets a saved flag and returns: no instances. |
| Projectile burst (`BulletClass::Detonate`) | Attached effects and critical hits, then the blast. | `LaunchSW` is empty on every stock warhead, so `Launch_Super_Weapons` is not called. |
| Line of fire (`TechnoClass::Clear_Line_Of_Fire`) | Wall and cliff test only. | `IsSubjectToGround` is false on every stock projectile, so a clear line stays clear and no height is read. |
| Animation end (`AnimClass::AI`) | `MakeInfantry`, then delete. | `CreateUnit.Type` is NULL on every stock animation: no spot marking, no random draw. A destroyed vehicle's `DestroyAnim` sets the death facings only when it has a `CreateUnit`. |
| Hit (`TechnoClass::Take_Damage`) | Shield, modifiers, damage. | `[AudioVisual]` `CombatAlert` is false, so `Raise_Combat_Alert` is not called. |
| Passenger unloading (`UnitClass::Unload_Passengers`) | One passenger per step; foot cells only. | `NoQueueUpToUnload` and `AmphibiousUnload` resolve to false, so the step and the cell test are as before. |
| Object upkeep (`TechnoClass::AI`, after attached effects) | Attached effects, then the charge turret. | `Shield.AI` returns (no shield type), `LaserTrails.Update_Techno` returns (no `LaserTrailN.Type` in the art and no effect instance), `Interceptor_AI` returns (`Interceptor=no`), `Passenger_Deletion_AI` returns (no `PassengerDeletion.Rate` or `.UseCostAsRate`), and `Release_Out_Of_Range` returns (`MindControlRangeLimit` is -1). |
| Weapon choice (`What_Weapon_Should_I_Use`) | Overpowered, Ares and naval rules, then armor. | The interceptor branch needs `Interceptor=yes`. `Forced_Weapon` returns -1 at once: no type sets a `ForceWeapon.*` or `ForceAAWeapon.*` key, so `Is_Set` is false and no distance is measured. `Allows_Target`, which now takes the firer, is true for a weapon without `CanTarget`, `CanTargetHouses` and `AttachEffect.Required*` or `.Disallowed*` keys. The shield branch needs an active shield. |
| Firing point (`Turret_Coord`) | `TurretOffset`, turret turn, then the FLH with the burst's side flip. | `Burst_FLH` is NULL without `FLH.Burst<n>` art, so the FLH and side flip are unchanged; `FLH_Coord(..., true)` does the same three matrix steps in the same order. |
| Burst delay (`Rearm_Delay`) | Unit `BurstDelay` entry, else `Random_Pick(3, 5)`. | `Burst_Delay` is -1 with no `Burst.Delays`, so the same entry or the same draw. |
| Target checks (`Passes_Before_Disguise_Roll`, `Weapon_Target_Refusal`, `Is_Allowed_To_Retaliate`, `Target_Threat`) | The target type's `Armor`. | `Targeting_Armor` returns `TClass->Armor` without an active shield, the same type; `Allows_Target` is true. |
| Firing (`Fire_At`) | Target checks, then the projectile. | `Note_Fired` returns (no instances), and the weapon attach needs `AttachEffect.*` keys. |
| Fire check (`Can_Fire`) | Locomotor, warp and target tests. | `Any_Active(IsDisableWeapons)` is false with no instances, so no new refusal. |
| Recloak (`Is_Allowed_To_Recloak`) | `IsCloakable` or an Ares effect. | `Any_Active(IsForceDecloak)` is false. |
| Area fire (`Spray_Or_Area_Fire_Target`, `Fire_At`) | The firer's cell. | `Area_Fire_Target` returns the cell for `AreaFire.Target=base` with no target filter, so `Fire_At` never sees NULL. |
| Lasers (`Laser_Zap`) | Stock thickness and house colour. | The `IsSingleColor` branch needs the key. |
| Moving and undeploying (`Can_Player_Move`, structure undeploy) | Deploy and stun tests. | `NoManualMove` is no on every type. |
| Open-topped range (`Weapon_Range`) | Passengers' shortest range. | `Set_Or(-1, [General] no)` is false, so the stock branch. `Phobos.Weapon_Range` returns the range at once with no instances. |
| Owner change (`Set_Owning_House`) | Unselect and transfer. | `AutoDeath_Owner_Changed` and `Note_Owner_Change` return at once; `Owner_Changed` finds no country `AttachEffect.AttachTypes`. |
| Damage (`Take_Damage`, `Apply_Damage_Modifiers`) | Hits under one point become one. | `Shield.Type()` is null, so `shield_took_all` stays false and `keep_zero` changes nothing. `RemoveDisguise` and `RemoveMindControl` are no on every warhead. `Armor_Multiplier(this, warhead, house)` is the old product when there are no Phobos instances, and the Phobos factors are 1. `Unkillable` needs an instance; `Note_Damaged` and `Destroyed` loop over none, and `Reflect` returns with no `ReflectDamage` instance. |
| Death (`Take_Damage`, after the death weapon) | The Ivan bomb. | `Revenge` returns without a damaging object; with one, no type sets `RevengeWeapon` and there are no instances, so nothing fires. |
| Disguise loss on a hit (`Take_Damage`) | Clears the disguise, then a mirage vehicle's look, then sets `MirageBlockedUntil`. | `Clear_Disguise` does the same two clears in the same order, then the same `MirageBlockedUntil`. |
| Cloak on a hit (`Take_Damage`) | `Do_Shimmer`. | `Is_Decloaking_Damaged_Targets` is the `[General]` value, yes by default, so `Do_Shimmer`. |
| Extra warheads and `Crit.Warhead` (`Detonate_Lone_Warhead`) | An `Invisible` burst or blast damage for the projectile's firer. | Now a call to `Detonate_Warhead_At` with the same firer, house, projectile type and arguments. Stock rules set neither key. |
| Death weapon (`Fire_Death_Weapon`) | Projectile at the centre. | `Detonate_Weapon_On_Self` makes the same `Create_Bullet` call, now through the form with a firer and house, which passes this object and leaves `CreditedHouse` alone. |
| Mind control (`Can_Capture`, `Capture_Unit`, `Free_Unit`, pips) | Refuse when full unless one slot; free all for one slot; release sound. | `MindControl.IgnoreSize` is yes, so every unit fills one slot and `Used_Slots` is the node count. `Capture_Allowed` refuses the same cases. `MultiMindControl.ReleaseVictim` is no, so no extra release. `Free_Unit` and `Capture_Permanently` default to not silent, and `[AudioVisual]` `MindControl.Permanent.ReplaceSilent` is no. |
| Mind control links (`Tactical`) | Drawn for every controller. | `MindControlLink.VisibleToHouse` is `all`, so `Is_Link_Visible_To` is true. |
| Projectile frame (`BulletClass::AI`) | Fuse and flight. | `Intercept_AI` returns false: no flags and no `InterceptorType`. `Update_Projectile` returns: no `LaserTrail.Types`. |
| Cluster scatter (`Bullet_Explodes`) | `Random_Pick(CELL_LEPTON, CELL_LEPTON * 2)`. | `ClusterScatter.Min` and `.Max` default to the same two numbers, so the same draw. |
| Burst (`BulletClass::Detonate`) | Shrapnel, shake, radiation, warhead effect, animation, debris, airburst, splits. | `Intercept_Projectiles` returns (no `InterceptorType`). `Apply_Target_Effects` returns before any roll: `Can_Crit` is false and no warhead has `AttachEffect.*` keys. `Combat_Anim` gets `critical=false`, so the same list and the same random pick for EMEffect. `ExtraWarheads` is empty. |
| Mind control warhead (`Apply_Warhead_Effect`) | `Capture_Permanently(firer, target)`. | The new `silent` argument is the rules' `MindControl.Permanent.ReplaceSilent`, no by default. |
| Split bomblets (`BulletClass::Split`) | Locked objects within five cells, firer rerolled on `Random_Double > 0.5`. | `RetargetSelf` is yes, so the firer stays a candidate, and `RetargetSelf.Probability` is 0.5, so the same roll; the new log line is written only in autotests. `Splits.TargetingDistance` is 1280 leptons (the same `<` test, height counted), `Splits.TargetCellRange` is 3 (the same draws), `AllowRepeatTargets` and `UseWeaponTargeting` are off, so no extra draw and no filter. The list never runs empty, so the new skip is not reached. Bomblets start at the carrier's position (no `TargetAsSource`, no scatter draw) with the weapon's `Damage`. |
| Airburst bomblets (`BulletClass::Airburst`) | One bomblet per covered cell, from the projectile's position. | `Airburst.UseCluster` is off, so the same cells in the same order; the damage is the weapon's `Damage` (`ApplyFirepowerMult` off) and the start is the projectile's position (no draw). |
| Shrapnel (`BulletClass::Shrapnel`) | None on an empty cell or a structure. | `Shrapnel.AffectsGround` and `.AffectsBuildings` follow `[CombatDamage]`, no by default, so the same returns. `Allows_Target` passes every object for a weapon without target filters or effect requirements, so the same pieces at the same objects. |
| Radial indicator (`BuildingClass` draw) | Owner only. | `Is_Radial_Indicator_Shown` is the owner test unless `[AudioVisual]` `RadialIndicatorVisibility` is set. |
| Structure production (`FactoryClass`, sidebar click) | Structures never queue. | `BuildingProductionQueue` is no, so `queues` matches the old test. |
| Frame drawing (`GScreenClass::Render`) | Map, panels, messages, super timers. | `Super_Bar_Draw` clears its state and returns while `UIControls.IsSuperBar` is false, and `Sidebar_Counters_Draw_Panel` returns while both counters are off: nothing is drawn. |
| Map clicks (`Point_Over_Map`) | The map rectangle less the modern panel and command bar. | `Super_Bar_Blocks_Point` returns false: its state is empty while the column is off. |
| Sidebar open and close (`SidebarClass::Activate`) | Buttons added and removed. | `Super_Bar_Activate` adds and removes a gadget whose click test finds no cameo, so it takes no input. |
| Superweapon click (`SelectClass::Action`) | The press code in the action. | The same code, moved to `SidebarClass::Press_Super_Weapon`: a right press clears targeting mode, a left press does what it did. |
| Credit readout (`CreditClass::AI`, `Graphic_Logic`) | Redraw on a money change, a timer or an observer's clock. | `Sidebar_Counters_Update` returns false while both counters are off, so no extra redraw; `Sidebar_Counters_Draw_Strip` prints nothing. |
| Commands | Registered list. | Eleven commands added, listed in the keyboard settings only when `SuperWeaponSidebarKeysEnabled` or `ToggleSuperWeaponSidebarKeyEnabled` is yes; a bound key does nothing otherwise. |
| Sidebar order (`BuildType` compare) | Superweapons, side, kind, tech level, cost, name. | Every `CameoPriority` is 0 and `SortCameoByName` is no, so the first two new tests never decide. |
| Harvester return (`UnitClass` unload) | The last ore cell. | `Ore_After_Unload` returns it: `HarvesterScanAfterUnload` is no. |
| Object creation (aircraft, building, infantry and unit constructors) | No shield. | `Shield.Init` leaves no shield: `ShieldType` is -1. |
| Limbo (`TechnoClass::Limbo`) | Attached effects leave. | `LaserTrails.Reset` clears an empty list; `Phobos.Limbo` loops over no instances. |
| Rules and art reading | Stock keys. | `[ShieldTypes]`, `[LaserTrailTypes]` and `[AttachEffectTypes]` are absent, no `AttachEffect.*` or `SuppressReflectDamage.Types` key names a type, the `[General]` `DiscardOn.*`, `ForceWeapon.InRange.*` and `ForceAAWeapon.InRange.ApplyRangeModifiers` defaults and the `[CombatDamage]` split and airburst defaults are absent, `LaserTrail0.Type` and `FLH.Burst0` are absent, and the two new ability names `CRITIMMUNE` and `CRITCHANCE` are named by no stock list. |
| Strength bar (`TechnoClass::Draw_Health_Bar`) | Health pips. | `Shield.Draw_Bar` and `Draw_Building_Bar` return at once for `TypeIndex` -1. |
| Tint and brightness (`Effect_Converter`, `Effect_Tint`, `Apparent_Brightness`) | Iron Curtain, berserk and airstrike tints. | `Phobos_Tint` is empty without an active shield tint or effect tint, so the added colours are 0 and `Phobos_Tinted_Brightness` returns the brightness it was given. |
| Type change (`Convert_Class`, deploy, undeploy) | Strength share and veterancy. | `ShieldClass::Convert` and `Take_Over` find no old shield type and leave the new object's own; the effect `Convert` and `Take_Over` loop over no instances. |
| Warhead burst (`Apply_Target_Effects`) | Critical hits. | `Has_Shield_Modifiers` is false without a `Shield.*` modifier key, so the early return is the same. |
| Open-topped fire (`Weapon_Range`, `Can_Fire`) | Transport range bonus and the passenger's own range. | Both new tests need `OpenTopped.UseTransportRangeModifiers` or `.CheckTransportDisableWeapons`, which default to no. |
| Sync check (`TechnoClass::Compute_CRC`) | Attached effects and timers. | `Shield.Compute_CRC` adds nothing without a shield, the Phobos effects add nothing without instances, and the passenger deletion countdown adds nothing while it is not running, which it never is with stock rules. These are the only CRC fields the branch adds. |
| Save games | Revision 154. | Revision 161; saves of earlier revisions are refused, as with any layout change. Laser trails and the crit recursion guard are not saved. Each object saves an empty Phobos effect list and its self-attach flag, and the rules save the empty effect type and group lists and the `[General]` defaults they read. Each weapon saves empty requirement lists, each warhead empty suppression lists, each techno type a null `RevengeWeapon` and unset `ForceWeapon` rules, each projectile type its default split and airburst keys, each techno type its default `PassengerDeletion` keys and each object a stopped deletion countdown, and each country an empty attach list. The rules save the sidebar's three switches, each side its five picture names and each superweapon type its three sidebar keys. |

New random draws, each behind a Phobos key: `AutoDeath.VanishAnimation` with more than one animation, `AreaFire.Target=random`, `ExtraWarheads.RollChances` and `.DetonationChances` below 1, a shield's hit, break and respawn animations, `Crit.Chance` above 0 (with `Crit.ActiveChanceAnims` of more than one, and `Crit.AnimList.PickRandom` or `EMEffect` on affected targets), `ArmorMultiplier.Chance` below 1, `ArmorMultiplier.HitAnim` and `ReflectDamage.Chance` below 1 on an attached effect. All use the synced generator.

Differences from Phobos in the keys ported on branch phobos-port:

- `LaunchSW` runs only for a projectile's burst (and its `ExtraWarheads`), not for the warheads of animations or superweapons. A weapon with `LaunchSW.RealLaunch=no` is left as it was: its charge, timer and ready state do not change, where Phobos lets a ready weapon flip to unready and ready again. `LaunchSW.DisplayMoney` is not read.
- `SubjectToGround` samples the line at the same cell steps and predicts the muzzle the same way. `SubjectToLand`, `SubjectToWater` and the trajectory keys are not read.
- `CreateUnit.Owner` `Invoker`, `Killer` and `Victim` all name the animation's own house; Phobos tells them apart where the animation is created. `CreateUnit.RemapAnim` is read and not applied. An aircraft is only set idle, and a jumpjet in the air is ordered to its own cell.
- `CombatAlert` tests the screen with the tactical view, not the whole window, and the `Insignificant` default uses the engine's `IsInsignificant`. Phobos's `Nonprovocative` is not read, so only `Malicious=no` suppresses by default.
- `NoQueueUpToUnload` covers vehicle transports; `NoQueueUpToUnload.Buildings` is not read.

Two stock changes are intended. The type-select key no longer selects structures that do not undeploy, as in Yuri's Revenge (the commit before `BuildingTypeSelectable`, described above). An object that is `Explodes=yes`, holds the explodes ability, or dies with a `Suicide=yes` current weapon now kills its passengers before its death weapon, as `TechnoClass::ReceiveDamage` does at 0x702603 (the commit before `Explodes.KillPassengers`); before, the passengers of such a vehicle got out. Regress should show it in `ivan-ifv-suicide` (the Crazy Ivan aboard the IFV now dies with it, credited to the IFV's attacker) and in any script that destroys a loaded `Explodes=yes` transport or absorber.

## Still to do, ranked

Counts are occurrences: MO rules and art / Gedo rules and art / Gedo maps.

### Gedo rules and art

| Rank | Feature | Tags | Use |
|---|---|---|---|
| 6 | Transport boarding (done for vehicles, see above) | `NoQueueUpToEnter`, `AmphibiousEnter`, `NoQueueUpToEnter.BoardDistance` (`[General]`, `true` in Gedo); `.Buildings` forms left | 0 / 1 / 0 each |
| 8 | Aircraft missions (done in part, see above) | `ExtendedAircraftMissions` (`[General]`, `true` in Gedo); `.FastScramble` and some fix hooks left | 0 / 1 / 0 |

Set to the Phobos default, so nothing to do until a mod changes them: `SkirmishUnlimitedColors=false`, `ExtendedToolTips=no`, `DisableEmptySpawnPositions=no`. `DebugKeysEnabled=no` (MO and Gedo) turns off Phobos debug hotkeys this engine does not have.

### Gedo maps

| Rank | Feature | Tags | Gedo map occurrences |
|---|---|---|---|
| 15 | Tooltip text | `UIDescription` | 29 |
| 21 | Floating money text of a launch | `LaunchSW.DisplayMoney`, `.Houses`, `.Offset` (done, see Floating credit text) | 0 each |
| 24 | Shields, Ares keys | `Shield.Steal`, `Shield.Assimilate` (`ShieldType` and `Shield.Penetrate` are done) | 1 each; the one map names a shield type it never defines |

`LaunchSW` fires the weapon through `Begin_Launch`, so its `Money.Amount`, deferment and messages apply. The engine's `Place` runs for a weapon the house does not own once it is marked charged for the shot. `Shield.Steal` and `Shield.Assimilate` are not Phobos keys.

After these, the rest of `phobos-tags.md` follows the order in [`priorities.md`](priorities.md). Three systems from that order wait for other work:

- Script attack actions 10000 to 10049: they need saved team state (the chosen target and its list position) and the `[AITargetTypes]` lists, a new save contract.

## Superweapon sidebar and counters design

### Parts

| Part | Contents |
|---|---|
| Layout arithmetic | `superbarlayout.h/.cpp`: pure functions for the rows and columns an area holds, the pyramid or rectangle fill, hit testing and the extent, with the contract test `tests/superbarlayout`. |
| Keys | `UIControls` (`uicontrol.h/.cpp`) holds the `[Sidebar]` keys of `uimd.ini`, reset with the rest of the file. The Side keeps the five PCX names, the superweapon type keeps `SuperBarAllow`, `SuperBarPriorityHouses` and `SuperBarRequiredHouses`, and the rules keep the default and the two hotkey switches. All are saved with their owners, which changes the layout of the saved rules, sides and superweapon types. |
| Column | `superbar.h/.cpp`: lists the weapons, lays them out, draws them onto the frame after the panels and the sidebar surface, and owns a gadget that takes the clicks. |
| Shared sidebar code | `SidebarClass::Super_Cameos` lists the cameos of the strip that carries superweapons, in strip order, so `CameoPriority` and the other sort rules apply. `StripClass::Draw_Special_Cameo` draws one cameo onto any surface. `SidebarClass::Press_Super_Weapon` is the press code the tab cameo already used. |
| Counters | `sidecounters.h/.cpp`: counts, colours and prints the two counters. |

### Layout and hooks

- The column area starts at the top left of `ScreenTacticalRect`, 2 pixels in for the classic interface and `HUD_MARGIN` for the modern one. The toggle button and the top picture sit above the first row. The area ends above the command bar (modern: `COMMAND_BAR_HEIGHT` and three margins; classic: the map rectangle already excludes the bar) and is a third of the map width at most.
- Rows: `(height - 48) / CameoHeight + 1`, held to `Max`. Columns: `(width - LeftOffset - 60) / (60 + Interval) + 1`, held to `MaxColumns`. A pyramid column holds the first column's rows minus its index.
- Drawing is in `GScreenClass::Render` next to the super timers, so it is redrawn every frame on the composite surface in both interfaces, over the map and under the messages. It uses opaque pieces only, because the GPU map layer shows through any pixel the frame leaves as the key colour.
- Input: the gadget joins `Buttons` while the sidebar is open (`SidebarClass::Activate`), overrides `Clicked_On` to test the mouse against the last frame's layout, and takes left and right presses and the hover. `Point_Over_Map` answers false over the pieces, which keeps the map's window-event path from selecting or ordering under them.
- Coexistence: the classic sidebar and the modern `Hud_Layout()` are untouched. The cameos stay on the tab, so the column never changes the strip's contents, saves, sort or tab flashing.
- Counters: classic, printed on the sidebar surface inside the credit strip from `CreditClass::Graphic_Logic`, which `CreditClass::AI` triggers when a counter's text or colour changes. Modern, printed on the frame along the bottom of the radar pane every frame, so it needs no trigger. Power is read each frame; harvesters are counted every half second.

### Differences from Phobos

- The cameos stay on the tab as well as in the column; the Phobos documentation does not say they leave it, and the engine's strips are saved game state.
- `SuperWeaponSidebar.Max` and `.MaxColumns` default to the screen's height and a third of its width; the Phobos documentation says only that `Max` depends on the resolution.
- A column's backing pictures are placed at its left edge, and the center picture repeats at the cameo row step. Phobos's placement was not available to compare.
- The toggle button is drawn at the top left of the area, and with no picture there is no button. The hotkey, when enabled, always works.
- The harvester counter counts vehicles whose type has `Harvester=yes` or `Enslaves=`; `Harvester.Counted` and structures with `ProduceCashAmount` are not read. A harvester is at work in the harvest, return, unload, move or enter mission; Phobos's rule for an active harvester was not available to compare.
- The counters print text only. Phobos's default icons (U+26A1 and U+26CF) need its font, so the power counter has no icon, `PowerLabel` and `PowerBlackoutLabel` are not read, and a blackout shows the number in grey.
- Both counters sit at fixed places with fixed colours; the Side keys `Sidebar.PowerDelta.*` and `Sidebar.HarvesterCounter.*` are not read.
- The counters are off on screen by default, and `PowerDelta.Show=yes` and `HarvesterCounter.Show=yes` no longer force them on as Phobos does. They allow the counter for a player who turned on our `ShowSidebarCounters` option (the **Show power and harvester counters** checkbox in the game controls dialog), which replaces the player settings `ShowPowerDelta` and `ShowHarvesterCounter`; one option covers both counters. A mod without either key still shows both counters for such a player, and `Show=no` hides one. The new keys `PowerDelta.Force` and `HarvesterCounter.Force` show a counter whatever the option and `Show` say; they are read from `[Sidebar]` of `uimd.ini`, of the rules file or a mod's rules overlay, and of a map's own rule overrides, so a map pack can force them without replacing `uimd.ini`. The force from the rules is saved with the rules. The difference is visual only: it has no effect on play, saves are unchanged apart from the two rules switches, and with nothing set and the option off no counter is drawn.
- `SuperWeaponSidebar.Significance` and the player setting `SuperWeaponSidebar.RequiredSignificance` are not read: the engine does not read the `[Phobos]` section of the player's settings file.
- The hotkey commands are named `SuperWeaponSidebarFire1` to `SuperWeaponSidebarFire10` and `ToggleSuperWeaponSidebar`, with English texts; Phobos's CSF labels are not read.
- There is no tooltip: the cameo's name is printed beside it while the mouse is over it.

## Shields design

A shield is a second strength pool with its own armor, set on a techno type by `ShieldType=`. Nothing below runs for an object whose type names no shield type, or names one with `Strength=0`, so stock data is unchanged.

### Parts

| Part | Contents |
|---|---|
| Shield types | `shieldtype.h/.cpp`: the `[ShieldTypes]` list and each type's keys, held in a list indexed by number like the declared armor types. A name that another key uses but `[ShieldTypes]` does not list is added too, as Phobos does. The list is saved with the rules. |
| Shield state | `shield.h/.cpp`: `ShieldClass`, one per techno (`TechnoClass::Shield`), modelled on `AttachedEffectsClass`. It holds the type number (-1 for none), the shield's strength, whether it is online, and the respawn, self-heal and combat-restart timers as frame stamps that can be paused, so they keep running while the object is in limbo, as Phobos timers do. |
| Damage | At the start of `TechnoClass::Take_Damage`, before `Apply_Damage_Modifiers`: an unforced hit on an active shield is split into shield damage (with the shield armor, `AbsorbPercent`, `ReceivedDamage.*`) and damage passed on (`PassPercent`, and what is left over when the shield breaks unless `AbsorbOverDamage`). A hit the shield takes whole is not raised to one point. Healing restores a damaged shield and passes on only when the shield is full. |
| Targeting | `TechnoClass::Targeting_Armor(warhead)` gives the shield armor while the shield is active and the warhead does not penetrate it. It replaces the techno armor in the four checks Phobos changes (passive acquire, the fire check, retaliation and the threat rating) and in the weapon choice against a shielded target. Damage after the shield still uses the techno armor. |
| Upkeep | `ShieldClass::AI` each frame: online state for `Powered` shields (EMP, deactivation, structure power), `SelfHealing.EnabledBy`, self-healing and respawn with their rates and combat restarts. |
| Effects | `BreakAnim`, `HitAnim`, `Respawn.Anim` (a random entry of each list), `HitFlash` and its colour keys, `BreakWeapon` and `Respawn.Weapon` set off on the object. |
| Warhead keys | `Shield.Penetrate`, `.Break`, `.BreakAnim`, `.HitAnim`, `.SkipHitAnim`, `.HitFlash`, `.BreakWeapon`, `.AbsorbPercent`, `.PassPercent`, `.ReceivedDamage.Minimum`, `.Maximum`, `.MinMultiplier`, `.MaxMultiplier`, `.AffectTypes`, `.Penetrate.Types`, `.Break.Types`. |
| Rules keys | `[CombatDamage]` `ShieldApplyArmorMult`, `[AudioVisual]` `Shield.ConditionYellow`, `Shield.ConditionRed`. |

The number rules (the percentage-or-absolute amounts, the damage split, the timers and the colour condition) are pure functions in `phobosrules.h` with unit tests.

### Later part

The later part is written and not yet built: the strength bar, the tint, the idle animation, the warhead modifiers, attaching and removing, the transfer over type changes and `Immune=yes`.

| Part | Contents |
|---|---|
| Strength bar | `ShieldClass::Draw_Bar` and `Draw_Building_Bar`, called at the end of `TechnoClass::Draw_Health_Bar`. A vehicle, aircraft or soldier gets its bar three pixels above the health bar, with the same left edge; a structure gets a row of pips six pixels left and three up from its first health pip. The frame choice, pip count and border frame are pure functions in `phobosrules.h`. |
| Tint | `Phobos_Tint(owner)` in `phobosobject.cpp` adds the tints of the shield and of the active effects that the local player's house may see. `TechnoClass::Effect_Converter` and `BuildingClass::Effect_Tint` add its colours, and the drawing of a shape or voxel adds its intensity after `Apparent_Brightness`, so the brightness that is saved and summed for sync never depends on the local player. A building redraws its animations when its tint changes (`Phobos_Tint_Changed`). |
| Idle animation | `ShieldClass::Update_Idle_Anim` keeps one status animation on the object, picked by the shield condition and the object's health, and removes it when the shield is down, the object is in limbo or cloaked, or the offline or temporal action says hide. `Apply_Anim_Action` pauses or warps it. |
| Warhead keys | `ShieldModifierRules` (`Shield.Respawn.*`, `Shield.SelfHealing.*`) and `ShieldAttachRules` on the warhead. `BulletClass::Apply_Target_Effects` calls `ShieldClass::Apply_Modifiers` for each object the burst reaches, before the attached effects and critical hits. The overrides live in two `ShieldModifier` records on the shield, which `Respawn`, `Self_Heal`, `Break` and `Note_Hit` read through `Terms`. |
| Changing type | `ShieldClass::Take_Over` for a deploy or undeploy (called from `UnitClass` and `BuildingClass` beside the veterancy copy) and `ShieldClass::Convert` from `FootClass::Convert_Class`. |

### Left for a later part

- `Shield.Steal` and `Shield.Assimilate` (Ares keys of the same family), the shield-broken trigger event, the healing-weapon test that treats a damaged shield as in need of repair, removing a parasite when a shield is healed, and the under-attack alert for a hit on the shield.
- `Tint.*` on a techno type is not read (it has its own rows in `phobos-tags.md`).
- `Pips.Background` and `Pips.Shield.Background` read SHP files only; a `.pcx` name leaves `PIPBRD.SHP`.

### Differences from Phobos in the shields

- Phobos applies `Shield.Break` with the other warhead modifiers when the burst reaches an object; this engine breaks the shield when the hit is dealt (`ShieldClass::Apply_Warhead`), after the attach and remove step and the overrides.
- The shield's idle animation is made again after a deploy or undeploy; Phobos carries the animation object over.
- The bar's pixel positions come from the original bar offsets and Phobos's offsets, not from a comparison with a running Phobos game; they need a screenshot check.
- `ConditionYellow` and `ConditionRed` take fractions only, as the Phobos source does, though its documentation also allows absolute values.

## Attached effects design

Phobos attached effects are named types, listed in `[AttachEffectTypes]`, that warheads, weapons, techno types and countries attach to objects for a time. Each type changes the object's numbers (firepower, armor, speed, reload, weapon range, critical hit chance), its abilities (cloak, weapons, death) or what it shows (animation, tint), and can end on conditions such as moving or firing. Critical hit modifiers (`Crit.Multiplier` and its kin), `Shield.AttachTypes`, `RevengeWeapon`, `ReflectDamage`, `LaserTrail.Type` on an effect and the `AttachEffect.Required*` weapon tests all depend on it. `phobos-tags.md` has 102 rows for it. Phases 1 to 3 are written (not yet built); the [Attached effect types](../../manual/content/systems/attached-effect-types.md) manual page describes it.

The engine already runs Ares attached effects (`code/attacheffect.h/.cpp`): one set of `AttachEffect.*` keys per warhead or techno type, kept in `TechnoClass::AttachedEffects`, whose multiplier products every caller already reads (`Fire_Damage`, `Apply_Damage_Modifiers`, `FootClass` speed, `Rearm_Delay`, cloaking, the shield's `ApplyArmorMult`). The Phobos effects are a separate list, `PhobosEffectsClass` in `code/phoboseffect.h/.cpp`, held as `AttachedEffectsClass::Phobos`. The multiplier queries multiply in its working instances, so those callers pick them up without change, and the Ares instances, their saved layout and their CRC stay as they were.

Nothing below runs while `[AttachEffectTypes]` is empty and no key names a type, so stock data is unchanged.

### Parts

| Part | Contents |
|---|---|
| Effect types | `effecttype.h/.cpp`: `EffectTypeClass`, one per `[AttachEffectTypes]` entry, held in a `NamedTypeList` and saved with the rules, as shield and laser trail types are. The name `AttachEffectTypeClass` is already the Ares settings class, so the Phobos class gets its own. `Groups` names become numbers in a second name list, so removal and weapon tests compare integers. Declared before the object types, read after them, like shield types. |
| Shared values | Dropped. Each kind keeps its own type class, and `Create_Status_Anim` and `Remove_Status_Anim` are the only shared code. |
| Instances | Written as `PhobosEffectsClass::EffectStruct`, one per instance, with the type's own effects carrying their delays per instance. Planned: `AttachedEffectsClass::EffectStruct` was to gain the Phobos fields: type number (-1 for an Ares effect), invoker (`TechnoClass *`, cleared in `Detach`), invoker house, source warhead, frames left and the starting duration, the online flag, the animation, the firing and damage counts for `DiscardOn`, and the `ArmorMultiplier.Delay` and `ReflectDamage.Delay` timers. A type's own effects keep a slot number (its place in `AttachEffect.AttachTypes`) with that slot's delay and recreation timers, replacing the single `SelfDelay`. |
| Attaching | `Attach_Phobos(owner, type, invoker, house, source, duration)`: the type filters (`AffectTypes`, `IgnoreTypes`, `AffectsTarget`), the Iron Curtain and Force Shield tests, then the `Cumulative` rules (`Cumulative.MaxCount`, `AttachEffect.CumulativeSourceMaxCount`, `CumulativeRefreshAll` and `.OnAttach`, `CumulativeRefreshSameSourceOnly`, `ReplaceLongerDuration`) as a pure decision in `phobosrules.h` that returns "add", "refresh this instance" or "refresh all", with unit tests. Duration overrides and `Duration.ApplyFirepowerMult` and `.ApplyArmorMultOnTarget` are applied before it. |
| Sources | Techno type (`AttachEffect.AttachTypes`, `.DurationOverrides`, `.Delays`, `.InitialDelays`, `.RecreationDelays`), country (the same plus `AttachEffect.AttachOnOwnerChange`), weapon (on firing, at the target) and warhead (each object the burst reaches). The warhead path uses the same object collection as critical hits, so `Apply_Critical_Hits` splits into `Detonation_Targets(coord)` and its crit part, and both use the list. |
| Removing | Warhead and weapon `AttachEffect.RemoveTypes`, `.RemoveGroups`, `.CumulativeRemoveMinCounts`, `.CumulativeRemoveMaxCounts`; `ExpireWeapon` with `.TriggerOn` (expire, remove, death, discard), `.CumulativeOnlyOnce`, `.UseInvokerAsOwner`. |
| Upkeep | In `AttachedEffectsClass::AI`, where the Ares effects tick: countdown, `Powered` online state (deactivation, EMP, structure power), `DiscardOn` tests, the animation's `OfflineAction` and `TemporalAction`, and recreation of a type's own effects. |
| Effects on the object | The multipliers through the existing queries. `ArmorMultiplier.AllowWarheads`, `.DisallowWarheads`, `.Chance`, `.Delay`, `.AffectsHouse` and `.HitAnim` need the warhead and attacker, so the armor query gains `Armor_Multiplier(warhead, attacker_house)`; the old form stays for callers that have no hit to judge, such as the damage trace. `ROFMultiplier.ApplyOnCurrentTimer` scales the running reload once on attach. `WeaponRange.Multiplier`, `.ExtraRange`, `.AllowWeapons`, `.DisallowWeapons` in `TechnoClass::Weapon_Range`. `Crit.Multiplier`, `.ExtraChance`, `.AllowWarheads`, `.DisallowWarheads` in `Crit_Chance`. `DisableWeapons` in the fire check. `Unkillable` in `Take_Damage`, leaving 1 strength. |

### Phases

1. Types, instances, attaching from techno types, weapons and warheads, removal, duration and cumulative rules, `Powered`, the four multipliers with the armor extras, `Cloakable`, `ForceDecloak`, weapon range, critical hit modifiers, `DisableWeapons`, `Unkillable`, the basic animation keys, `ExpireWeapon`, and the `DiscardOn` conditions that need no new tracking: `entry`, `move`, `stationary`, `firing`, `receiveddamage`, `selling`, `undeploying`, `invokerdie`, `ammo`, `health`, `ownerchange`.
2. Weapon requirements (`AttachEffect.RequiredTypes`, `.DisallowedTypes` and their groups, counts, houses, `.IgnoreFromSameSource`, `.SameSourceOnly`, `.CheckOnFirer`), country effects, `RevengeWeapon`, `ReflectDamage` and the warhead `SuppressReflectDamage` keys, `LaserTrail.Type` (the laser trail list already exists), the remaining `DiscardOn` conditions (`drain`, `inrange`, `outofrange`, `harvesting`, `mission`, `landtype`, `sequence`) and the `[General]` `DiscardOn.*` defaults. All written.
3. Drawing: `Tint.*` (shared with the shield tint), `CumulativeAnimations`, `Animation.HideIfAttachedWith`, `Animation.DrawOffsetN`, `AllowTransfer` and `.Convert` with `PhobosEffectsClass::Convert` and `Take_Over`, and the open-topped `UseTransportRangeModifiers` and `CheckTransportDisableWeapons` keys. All written, not yet built.

Each phase is one code commit per part plus one docs and tests commit, so a build can bisect them.

### Sync, saves and stock data

- Instances are game state: saved in `AttachedEffectsClass::Serialize` (a save revision bump) and added to `Compute_CRC` only for Phobos instances, so a game without them keeps its sync values, as the shield does.
- Random rolls: `ArmorMultiplier.Chance` and `ReflectDamage.Chance` roll the synced generator only when below 1, `ArmorMultiplier.HitAnim` and `ExpireWeapon` animation picks only with more than one entry. Nothing rolls without an instance.
- The Ares effects keep their behaviour and their place in the list; a Phobos instance is appended after them.

### Questions to settle with a runtime comparison or a decision

Settled from the Phobos source for phase 1:

- Effects on a passenger or a garrison occupant do not count down: Phobos's effect update returns for an object in limbo. No key was needed.
- Ares and Phobos effects stack as a plain product, and each kind keeps its own refresh rule.
- `Duration.ApplyArmorMultOnTarget` counts the new effect's own armor multiplier on attach and not again on a restart.
