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
| Used by Mental Omega or Gedo Edition | 472 | 441 (93.4%) | 472 (100%) |
| All tag names in `tools/data/ares.txt` | 801 | 580 (72.4%) | 741 (92.5%) |
| Rows of `ares-tags.md` that start with a tick | 1107 | 119 before the ticks were refreshed, 650 after | 829 |

The figures under "Read now" count the commits listed under [Not yet built or tested](#not-yet-built-or-tested). Batch 12 (the interface keys) took the read tags from 718 to 741 and the ticked rows from 801 to 829, counting rows that start with a tick; the tag scanner counts a name as read when a string in `code/` names it, and `Color.X.*` and `Color.<kind>.*` are one name each.

## Unread tags that Mental Omega or Gedo Edition use

None. `DebugKeysEnabled` now switches the Dump Types, Dump AI Base Plan and Map Snapshot commands; the Ares AI Control command it also covers does not exist here ([design note](specs/ai-control.md)). `InfantryHeal` is shown under Ares rules at the default the Ares page gives; which cursor the real game shows in its place without a `[MouseCursors]` entry still needs a look at the real game, and `UnitRepair` is not read, because the stock cursor its default `Repair` names is not certain.

`Hero=` (34 uses in each mod) is not an Ares tag: no page of the Ares documentation defines it, and Phobos does not either. A black-box run of the real game with Ares (2026-11-29, Mental Omega's TANY and VOLKOV with `Hero=` on and off) showed no difference in insignia, fight or outcome, so it is a Mental Omega-side tag and we do not read it. Sidebar, build and promotion behaviour were not tested.

`StartInMultiplayer.WithConst` matched the Ares page in the same runs for the Allied case: a skirmish country started with a built construction yard instead of an MCV, and with `Bases=No` it started with nothing. A later run (2026-12-09) gave the Soviet, Epsilon and Foehn countries a built construction yard and no other unit too. We now read it (`code/scenario.cpp`, `Create_Units`): the first buildable `BuildConst` structure stands at the start in place of the base unit, and Mental Omega's ConYard Start option starts both an Allied and a Latin country with a yard (`tests/autotest/mo-start-conyard.txt`). The start unit count, blocked placement and Unholy Alliance are not checked against the real game.

`Foundation.*`, `FoundationOutline.*`, `UC.*`, `EVA.Detected` and the `Missile.*` flight keys were already read; the scanner missed the `Missile.*` keys because the source builds their names from a `"Missile."` prefix, which it now follows.

Map data that Mental Omega uses and the engine does not run (static count of 946 maps and `AIMO.INI`, 2026-12-09): team script action 67 (Take Vehicles) is used once, in `AIMO.INI` team `FOEST019-G`, and the team stays on that line. Events 63-65, 67-70, 74, 76, 78-80 and 87, and script actions 65 and 66, are not used by Mental Omega. Trigger event 88 (All KeepAlive Buildings Destroyed) is used 43 times in 12 co-op maps such as `coop_abalance.map`, mostly as the "seat sold out" win trigger of Player @ C and Player @ D (a fire sale and a win once that seat owns no KeepAlive building); events 87 and 88 now run (`code/tevent.cpp`, `HouseClass::Has_Keep_Alive_Object`, `tests/autotest/events-keepalive-buildings.txt` and `events-keepalive-objects.txt`).

## Parts of done features still missing

- Prism forwarding: `PrismForwarding.Intensity` is read from the firing tower for every beam of its network, and each beam's gain counts the longest chain behind the tower that draws it. In the 2026-11-29 runs `Intensity=3` made the beam of a long chain visibly thicker than a one-tower beam, as the page says; the default was not compared and the thickness was not measured.
- Prism damage: settled by a single-volley run of the real game (2026-12-03, `scratch-agent/moref/q1129/FINDINGS.md` section 5): each supporter adds the full `PrismSupportModifier`, as the Ares page says. A 400-damage shot did 400, 900, 1400, 1900 and 2400 with 0 to 4 supporters, kill thresholds pinned it to within one point, `PrismSupportModifier=50%` gave 800 with 2 supporters, chain position does not matter, and `MaxChainLength` does not count the firing tower. `[General]` `PrismSupportScale` now defaults to 100% (the earlier 50% came from a run whose weapon override the game ignored).
- Culling: the health is checked before the hit lands, as the stock squid checks it. Confirmed against the real game on 2026-11-29: a 1050-strength target at 100% took a 600 damage hit and survived at about 43%, below the 50 threshold, and one at 59% survived a 100 damage hit at about 49%, while a 30% target was culled at once. Mental Omega sets `Culling=yes`, `Culling.BelowHealth` and `Culling.Chance`, so `Culling.BelowHealth` fills all three ranks and the per-rank keys still replace it; with only `Culling.RookieBelowHealth` and no `Culling=yes` the real game culled nothing, as we do.
- Debug commands: AI Control is not implemented. The event list has room for it, but the Ares pages do not say what it does to the house, so it waits for a black-box run ([design note](specs/ai-control.md)).
- Loading screen colours: a campaign mission whose name starts with `YUR` falls back to `Purple` without a `YuriLoad` scheme, as Yuri's side does in multiplayer; the campaign page names no fallback.
- Death bombs: the icon shows the frame after the last whole pair (frame 12 of `BOMBCURS.SHP`, as `BombClass::GetCurrentFlickerFrame` returns for a death bomb), and the ticking sound plays as for a time bomb. The Ares page says only that a death bomb shows "its only frame"; both need a black-box check. Gamemd itself never plants a death bomb.
- Ion cannon warheads: the blast's damage is credited to no one, as the superweapon's blast is, and a blast in progress is not saved. The Ares page says neither; both need a black-box check.
- Drop pods: `[General]` `DropPodMinimum` and `DropPodMaximum` keep our defaults of 3 and 5 when unset, where the Ares page gives 0, so rules that set neither drop as before.
- `PreImpactAnim.Moves`: the projectile takes the animation's position each frame and aims at its cell at the end; no stock animation moves, so the move itself needs a moving test animation.
- Random country weights: a pick is weighted in three places, each drawing as before when every weight is 1: a computer player's country in `Assign_Houses` (`scenario.cpp`, the game's own random numbers, `AIRandomSelectionWeight`), the person's Random choice in the skirmish menu, and Random seats in the CnCNet room (both off the game's random numbers, `RandomSelectionWeight`). A seat the spawn file or lobby names keeps its country; for a computer seat the roll is still made, as before. With every weight 0 the pick ignores the weights. Where Ares itself rolls is not documented, so the real game may weight a different step.
- Harvester explosion: under Ares rules (rules with `[ArmorTypes]`) the Tiberian Sun 1.5-cell C4Warhead blast is replaced by `TiberiumExplosiveWarhead` with its own `CellSpread`, so Ares rules with `TiberiumExplosive=yes` and no warhead deal no blast damage, as the Ares page says; neither the stock rules nor Mental Omega's set `TiberiumExplosive=yes`. The strength stays the sum of load times `Power`; the Ares page gives no formula.
- `FactoryOwners.Permanent`: the kept plans count for every kind of factory, and the first owner is the structure's recorded original owner, else its owner at capture.
- `SpawnsParticle.Range*`: a random distance between the two in a random direction; a maximum below the minimum counts as the minimum.
- Tiberium damage: the hit comes on the update after the object reaches the centre of a tiberium cell, not in the same call, so the movement code never runs on a destroyed object. The visceroid chance applies to any infantry, vehicle or aircraft, not only to infantry as in Tiberian Sun.
- Tiberium healing: a step falls on the frames that are a whole number of heal delays into the game, as self-healing does, not on a timer per object; the Ares page does not say which. `URepairStep`, which the Ares page names as the vehicle default, falls back to `RepairStep` when unset.
- `TiberiumRemains`: the patches are of the tiberium in the cell where the object died, else the first tiberium type, at the smallest growth stage; the Ares page names neither.
- `SpyEffect.SuperWeapon`: a house that already has the super weapon keeps the one it has; the one-shot grant works as a super weapon crate, the permanent one as the full-special trigger action.
- Low-power wear (`Degrade.*`): the Ares page does not define low power, so any shortfall counts, as for the low-power warning. Each step is an ordinary unforced C4Warhead hit with no attacker, so armor and the Iron Curtain apply; both readings need a black-box check.
- `SpyEffect.SabotageDelay`: the charge credits no one with the kill, and a structure that already carries a C4 keeps its timer.
- `OverlayExplodeThreshold`: 0, the default, adds no check, so explosive overlays go off as in the stock game.
- `Harvester.KickDelay`: only a written type value below 0 stops the wake-up; the `[General]` `SlaveMinerKickFrameDelay` keeps its stock meaning.
- AutoRepel and PlayerAutoRepel: a civilian is an object of a `MultiplayPassive=yes` house, and it is "attacking" when its current target is an object of the scanning house or an ally. The Ares page defines neither, so both are our reading and need a black-box check.
- Cursors: `UnitRepair` is not read, because which stock cursor its default `Repair` names under Ares needs a look at the real game.
- `Damage.Deployed` keeps at least one point of damage, as `ProneDamage` does; whether Ares keeps that minimum needs a black-box check.
- `DamageAirConsiderBridges` takes the deck's height off any blast at or above it over a bridge cell; the Ares page covers only a blast on the deck.
- Detection lines: `EVA_CloakedUnitDetected` and `EVA_SubterraneanUnitDetected` play only when the enemy-sensed radar event is raised, so the radar event's own suppression of events near one already on the radar also thins the lines; the Ares pages do not say which of the two paces the line. `StealthSpeakDelay` and `SubterraneanSpeakDelay` are timed on this machine from the game frame and are not saved.
- Dialog colours: `Color.Border1` colours the outline of list and dialog boxes as well as the light edge of raised boxes, and `Color.Border2` only the dark edge; where Ares puts each is our reading and needs a screenshot against the real game. Text takes the palette entry nearest the colour, not the exact colour. `Checkbox`, `Observer`, `Groupbox` and `Slider` kinds are read but no control of those kinds prints text with them, and the check list and colour list controls keep their own colours.
- Campaign list: without `CampaignListSize` the list keeps its own six rows, where Ares counts seven. The summary area is four lines under the difficulty, and the dialog grows by its height when any listed campaign has a summary; both sizes need a screenshot.
- Banners: `GraphicalText.Image` is drawn centred as before; a missing file leaves the text caption, and Ares may fall back to `GRFXTXT.SHP`.
- Cameo palettes: the palette applies to the sidebar cameo and to the cameo drawn over a structure that builds the type; the cameo in the tooltip or dropship screens, if any, keeps `CAMEO.PAL`.
- `Rubble.Destroyed`: done for the destroyed side only; `Rubble.Intact.*`, the `RepairTrench` cursor that the Ares page gives Engineers over a rubble structure, `IsTrench` and the rule that rubble may not hold occupants or passengers are not. The real game (2026-12-03, `scratch-agent/moref/q1129/FINDINGS.md` section 8) put the replacement in at once for the destroyed structure's owner, as a live structure at about full strength, which we match. Our readings that need a black-box check: the replacement stands with no buildup; it is placed when the destroyed structure leaves the map, so that structure's own explosions can still damage it (the three pillboxes of `ares-rubble-destroyed.txt` lost 8 to 24 points that way); `civilian` is the first house of the Civilian side, `special` and `neutral` the house of that country, and the destroyed structure's owner when there is none; a percentage strength rounds down to at least 1; a structure with these keys leaves no `LeaveRubble` ruins; `Rubble.Destroyed.Anim` plays at the structure's centre, also when the foundation differs. A replacement of another foundation is skipped with a log line, where Ares stops the game.
- Laser waves (`Wave.IsLaser`, `Wave.IsBigLaser`): the band is gamemd's unused laser wave, drawn in the Ares default colour 64,0,96. It matches the real game's picture (2026-12-03, `scratch-agent/moref/q1129/FINDINGS.md` section 9): a straight, see-through violet band about 10 pixels wide at 1280x720, over dark ground about 40 red and 60 blue brighter. A per-frame sampling of the real game (2026-12-06, 21 volleys at 46 frames each, 1000 frames) closed the one open point: every volley's first frame already shows the band at full length from muzzle to target, and it then only fades. The earlier impression that it grew from the muzzle came from the faded band dropping below the screenshot colour threshold, so we add no growth; gamemd's laser wave is built at full length too (`WaveClass::WaveClass`, 0x75E950). `AmbientDamage` is dealt as on the Ares page (`ares-wave-ambient.txt`). Which flag wins when a weapon sets both is our choice (`Wave.IsLaser`).
- Promotion types: a change is refused for another locomotor, for passengers that would not fit, for a type with a temporal, mind control or parasite primary weapon when the object has no such manager, and for an infantryman whose transport no longer takes the new type (passenger lists, `SizeLimit`, room by size). The owner's prerequisites are checked again after a change (`IsRecalcNeeded`). We test the new type's primary and elite primary weapon, as the game builds a manager from the primary weapon. Mental Omega and Gedo Edition set no `Promote.VeteranType` or `Promote.EliteType` (2026-12-04), so none of these refusals can trigger with their data. Ares does not say whether a refused change is tried again; ours is not, until the next rank.

## Other unread Ares tags

Not used by either mod, ranked by [`priorities.md`](priorities.md). Each line is one feature family.

1. Small per-type switches: `ImmuneToSaboteurs` (needs saboteur support first: no saboteur infantry exists yet), `CloakHeight`, `QuickExit`, `HoverSound`, `TakeVehicle`, `Temporal.WarpAway`, `Assaulter.Level`, `Bunker.Raidable`, `CanBeOccupiedBy`.
2. Weapons and warheads: `SolidLevel`.
3. Superweapons: `SW.AnimationVisibility`.
4. Buildings: `Rubble.Intact.*`, `Factory.ExplicitOnly`, `IsTrench`, `RepairTrench`, `TogglePowerDelay`, `DeactivateDimEMP`, `DeactivateDimOperator`, `DeactivateDimPowered`, `ReturnStructures`.
5. Harvesters: none left.
6. Tiberium: `TiberiumSpill`.
7. Spotlights and lights: `Spotlight.AttachedTo`, `Spotlight.Disable*`, `DiskLaserAnimEnabled`.
8. Multiplayer start and AI: `StartInMultiplayer.Types`, `StartInMultiplayerUnitCost`, `AllowMultiEngineer`, `BuiltAt`.
9. Interface: done in batch 12 except `DialogBackground.Image`, `DialogBackground.Palette`, `CampaignList`, `CampaignX` with its `.Image`, `.Palette` and `.Subline`, `HoverSound` and `AllowMultiEngineer`, which the skip list below explains.

### Skipped until a runtime comparison

These need the real game to settle what the Ares page leaves open, so they stay unread:

| Tag | Open question |
|---|---|
| `CloakHeight` | The engine has no cloak-height check yet, and where the stock rule that only grounded objects cloak applies needs research first. |
| `Factory.ExplicitOnly` | Depends on `BuiltAt`, which is not read. |
| `TogglePowerDelay` | Times the AI's power toggling, which the engine lacks; the Ares page says the order of shutdowns and restarts is unspecified. |
| `TiberiumSpill` | The page does not say where the spilled bales land. |
| AI Control | See [the design note](specs/ai-control.md). |
| `QuickExit` | Our main menu's Exit Game already quits without a confirmation box, so the key would change nothing; the stock confirmation it skips belongs to the menu work first. |
| `SolidLevel` | A shooter that fires through obstacles at or below the level, destroying them first, or moves elsewhere: the engine has no such targeting, and the order of the obstacle shots needs the real game. |
| `SW.AnimationVisibility` | The default depends on the superweapon type and the Ares page does not list it, nor what `allies` and `team` each include. |
| `Rubble.Intact.*`, `RepairTrench`, `IsTrench` | The Engineer side of rubble and the trenches: a rubble structure that an Engineer turns back into a structure, the forced Engineer cursor, and occupants moving between trench pieces. Their capture, cursor and occupant steps need the real game to match. `Rubble.Destroyed.*` is done without them. |
| `Spotlight.AttachedTo`, `Spotlight.Disable*`, `DiskLaserAnimEnabled` | Drawing changes that need screenshots to check. |
| `StartInMultiplayer.*`, `StartInMultiplayerUnitCost`, `BuiltAt` | The starting-unit purchase and factory choice need runtime comparison of which units each country gets and which factory builds. |
| `AllowMultiEngineer` | A skirmish menu checkbox for a rule (one engineer captures, or several) whose stock behaviour needs a comparison with the real game first. |
| `DialogBackground.Image`, `DialogBackground.Palette` | The load, save and reconnection dialogs are shell documents, which have no way to draw a shape frame in a palette behind their text yet; it needs the shell's texture path and screenshots. |
| `CampaignList` | Our campaign screen is already a scrolling list for every file, so the key has no second layout to switch to. |
| `CampaignX`, `CampaignX.Image`, `CampaignX.Palette`, `CampaignX.Subline` | They describe the original image buttons of the campaign menu, which our list replaces; no screen shows them. |
| `HoverSound` | No campaign menu, classic or modern, plays a sound on hover yet, and the Ares defaults for the original campaigns would add sounds to stock menus; it needs the hover hook and a listening check. |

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
| Add the Ares Dump Types and Dump AI Base Plan commands and DebugKeysEnabled | `DebugKeysEnabled`, `TXT_COMMAND_DISABLED`, the Dump Types and Dump AI Base Plan commands | `ares-debug-keys-on.txt`, `ares-debug-keys-off.txt` | not built |
| Show the Ares InfantryHeal cursor for healing infantry under Ares rules | `InfantryHeal` | `infantry-heal-ares.txt`, `infantry-heal-stock.txt` | not built |
| Read Ares Damage.Deployed for deployed infantry | `Damage.Deployed` | `ares-damage-deployed.txt` | not built |
| Tint waves in the house colour with Ares Wave.IsHouseColor | `Wave.IsHouseColor` | `ares-wave-house-color.txt` (window shots) | not built |
| Read Ares IvanBomb.FlickerRate per bomb weapon | `IvanBomb.FlickerRate` | `tests/ivanrules`, `ares-ivan-flicker.txt` (window shots) | not built |
| Read Ares VoiceAirstrikeAbort on designators and aircraft | `VoiceAirstrikeAbort` | `ares-airstrike-abort-voice.txt` | not built |
| Read Ares Unsellable on vehicles and aircraft and UnitsUnsellable | `UnitsUnsellable`, `Unsellable` on vehicle and aircraft types | `ares-units-unsellable.txt` (new `candemolish` probe) | not built |
| Read Ares DamageAirConsiderBridges for blasts on bridge decks | `DamageAirConsiderBridges` | `ares-damage-air-bridges.txt` | not built |
| Add the Ares Map Snapshot command, gated by DebugKeysEnabled | The Map Snapshot command | `ares-debug-keys-on.txt`, `ares-debug-keys-off.txt` | not built |
| Read Ares Cloakable.Deployed and Cloakable.Powered | `Cloakable.Deployed`, `Cloakable.Powered` | `ares-cloak-states.txt` | not built |
| Select deployed forms with type select under Ares TypeSelectUseDeploy | `TypeSelectUseDeploy` | `ares-type-select-deploy.txt` | not built |
| Read Ares FactoryPlant.Multiplier | `FactoryPlant.Multiplier` | `tests/productionrules`, `ares-factory-plant-multiplier.txt` | not built |
| Read Ares RetargetSelf for splitting projectiles | `RetargetSelf` | `ares-retarget-self.txt` | not built |
| Pick Ares loading text colors for Yuri's side and by mission name | `YuriLoad`, the MISSIONMD.INI `LoadScreenText.Color` | `tests/loadscreenrules` (no autotest: the `rules` step comes after the loading screen) | not built |
| Read Ares SpyEffect.KeepRadar | `SpyEffect.KeepRadar` | `spy-keep-radar.txt` | not built |
| Read Ares Bolt.ParticleSystem for electric bolt sparks | `Bolt.ParticleSystem` | `ares-bolt-sparks.txt` | not built |
| Plant Ares death bombs with IvanBomb.DeathBomb | `IvanBomb.DeathBomb` | `tests/ivanrules`, `ares-death-bomb.txt` | not built |
| Plant Ares death bombs on allies with IvanBomb.DeathBombOnAllies | `IvanBomb.DeathBombOnAllies` | `ares-death-bomb-allies.txt` | not built |
| Read CanDetonateDeathBomb and Ares IvanBomb.CanDetonateDeathBomb | `IvanBomb.CanDetonateDeathBomb`, the gamemd `[CombatDamage]` `CanDetonateDeathBomb` | `ares-death-bomb-detonate.txt` | not built |
| Set off ion cannon blasts from Ares IonCannon warheads | `IonCannon` | `ares-ion-cannon.txt` | not built |
| Read Ares IonCannon.Damage | `IonCannon.Damage` | `ares-ion-cannon-keys.txt` | not built |
| Read Ares IonCannon.Warhead | `IonCannon.Warhead` | `ares-ion-cannon-keys.txt` | not built |
| Read Ares IonCannon.Blast | `IonCannon.Blast` | `ares-ion-cannon-keys.txt` | not built |
| Read Ares IonCannon.Beam | `IonCannon.Beam` | `ares-ion-cannon-keys.txt` | not built |
| Read Ares IonCannon.Rock | `IonCannon.Rock` | `ares-ion-cannon-keys.txt`, `ares-ion-cannon.txt` | not built |
| Fix the line break inside the candemolish log string | - (review fix, batch 3 step) | - | not built |
| Fix Dock_Unload_Dir access for the harvester code in unit.cpp | - (review fix, batch 1 dock keys) | - | not built |
| Fix the Docking_Coord_For comment left above the dock unload helpers | - (review fix) | - | not built |
| Fix the DefaultSparkSystem page, which called the key unused | - (manual) | - | - |
| Read Ares Carryall.Allowed for carryall pickups | `Carryall.Allowed` | `ares-carryall-allowed.txt` | not built |
| Read Ares Carryall.SizeLimit | `Carryall.SizeLimit` | `ares-carryall-size.txt` | not built |
| Read Ares Debris.Chance for tiberium chain reactions | `Debris.Chance` | `ares-debris-chance.txt` | not built |
| Turn computer units on attacking civilians with Ares AutoRepel | `AutoRepel` | `ares-auto-repel.txt` (new `neutralstrike` step) | not built |
| Turn player units on attacking civilians with Ares PlayerAutoRepel | `PlayerAutoRepel` | `ares-player-auto-repel.txt` | not built |
| Read Ares RelativeDamage.Terrain for terrain objects | `RelativeDamage.Terrain` | `tests/warheadrules`, `ares-relative-terrain.txt` | not built |
| Read Ares BridgeAbsoluteDestroyer for bridge damage | `BridgeAbsoluteDestroyer` | `ares-bridge-absolute.txt` | not built |
| Read Ares PreImpactAnim.Moves | `PreImpactAnim.Moves` | `ares-preimpact-moves.txt` | not built |
| Read Ares HunterSeeker.EmergeSpeed per vehicle type, and the four other HunterSeeker.* keys, one commit each | `HunterSeeker.EmergeSpeed`, `.AscentSpeed`, `.DescentSpeed`, `.DetonateProximity`, `.DescendProximity` | `ares-hunter-seeker-keys.txt` (new `heights` step) | not built |
| Read the Ares [General] DropPodMinimum, DropPodMaximum and DropPodTypes, one commit each | `DropPodMinimum`, `DropPodMaximum`, `DropPodTypes` | `ares-droppod-general.txt` | not built |
| Fix a RelativeDamage hit with no percentage going on as a 1-point hit | `RelativeDamage.*` | `ares-relative-zero.txt` | not built |
| Read Ares Harvester.LongScan, .ShortScan, .ScanCorrection, .TooFarDistance and .KickDelay, one commit each | `Harvester.*` | `tests/economyrules`, `ares-harvester-longscan.txt`, `ares-harvester-shortscan.txt`, `ares-harvester-toofar.txt`, `ares-harvester-kickdelay.txt` | not built |
| Read Ares ExplosionDamage and ExplosionWarhead for tiberium chain reactions | `ExplosionDamage`, `ExplosionWarhead` | `ares-tiberium-explosion.txt` | not built |
| Read Ares OverlayExplodeThreshold for explosive overlays | `OverlayExplodeThreshold` | `ares-overlay-explode-threshold.txt` | not built |
| Read Ares SpyEffect.SabotageDelay for spied structures | `SpyEffect.SabotageDelay` | `spy-sabotage.txt` | not built |
| Read Ares Degrade.Enabled, .Percentage, .AmountNormal, .AmountConsumer, .Amount and Degrades, one commit each | `Degrade.*`, `Degrades` | `tests/economyrules`, `ares-degrade.txt`, `ares-degrades-off.txt` | not built |
| Read Ares TiberiumDamageEnabled, and Damage and Warhead on tiberium types, one commit each | `TiberiumDamageEnabled`, `Damage`, `Warhead`; makes `TiberiumProof` and `TiberiumTransmogrify` act | `tests/economyrules`, `ares-tiberium-damage.txt` | not built |
| Read Ares TiberiumHealEnabled, Heal.Delay, Heal.Step, Heal.IStep and Heal.UStep, one commit each | `TiberiumHealEnabled`, `Heal.*`, `URepairStep`; makes `TiberiumHeal` act | `ares-tiberium-heal.txt` | not built |
| Read Ares TiberiumRemains for tiberium left by the dead | `TiberiumRemains` | `ares-tiberium-remains.txt` | not built |
| Read Ares TiberiumExplosiveWarhead and TiberiumExplosiveAnim for exploding harvesters | `TiberiumExplosiveWarhead`, `TiberiumExplosiveAnim` | `ares-harvester-explosive.txt` | not built |
| Read Ares ClonedAs for cloning structures | `ClonedAs` | `ares-cloned-as.txt` | not built |
| Read Ares DamageSparks, DamageSparksParticleSystems and DamageSmokeParticleSystems, one commit each | `DamageSparks`, `DamageSparksParticleSystems`, `DamageSmokeParticleSystems` | `ares-damage-particles.txt` | not built |
| Read Ares SpawnsParticle.RangeMinimum and RangeMaximum for animations | `SpawnsParticle.RangeMinimum`, `SpawnsParticle.RangeMaximum` | none: the scatter needs a screenshot or a particle position log | not built |
| Read Ares RandomSelectionWeight and AIRandomSelectionWeight, one commit each | `RandomSelectionWeight`, `AIRandomSelectionWeight` | `tests/objectkeyrules`; no autotest, as the computer's country also depends on the launch setup | not built |
| Read Ares FactoryOwners.Permanent for captured structures | `FactoryOwners.Permanent` | `ares-factoryowners-permanent.txt` | not built |
| Read Ares SpyEffect.SuperWeapon and SpyEffect.SuperWeaponPermanent, one commit each | `SpyEffect.SuperWeapon`, `SpyEffect.SuperWeaponPermanent` | `spy-superweapon.txt`, `spy-superweapon-permanent.txt` | not built |
| Read Ares SensorArray.Warn for sensed objects | `SensorArray.Warn` | `ares-sensor-warn.txt` | not built |
| Play Ares EVA_CloakedUnitDetected and EVA_SubterraneanUnitDetected | `EVA_CloakedUnitDetected`, `EVA_SubterraneanUnitDetected` | `ares-detect-eva.txt` with the `ares-detect-eva` mod | not built |
| Read Ares StealthSpeakDelay and SubterraneanSpeakDelay, one commit each | `StealthSpeakDelay`, `SubterraneanSpeakDelay` | `ares-stealth-speak-delay.txt`; none for the underground line, as no stock unit goes underground | not built |
| Read Ares InfantryElectrocuted for InfDeath=5 deaths | `InfantryElectrocuted` | `ares-infantry-electrocuted.txt` | not built |
| Read Ares AnimLength for rotating projectiles | `AnimLength` | `tests/projectilerules`; no autotest, as the frame is only drawn | not built |
| Read Ares Message.Color for superweapon messages | `Message.Color` | none: the message list has no log line, so it needs a screenshot | not built |
| Read Ares CameoPalette and SidebarPalette, one commit each | `CameoPalette`, `SidebarPalette` | none: needs a screenshot of the sidebar | not built |
| Read Ares Color.Border1, Color.Border2, Color.Text, Color.X.Text, Color.Selection, Color.X.Selection, Color.Disabled and Color.X.Disabled, one commit each | `Color.*` of `[UISettings]` | `tests/uicolors`; the drawing needs a screenshot | not built |
| Read Ares GraphicalText.Image and GraphicalText.Palette, one commit each | `GraphicalText.Image`, `GraphicalText.Palette` | none: needs a screenshot of a won or lost mission | not built |
| Read Ares ShowDebugCampaigns, Summary, ShowSummary and CampaignListSize, one commit each | `ShowDebugCampaigns`, `Summary`, `ShowSummary`, `CampaignListSize` | `tests/campaignlist`; the screen needs a screenshot | not built |
| Draw Ares laser waves with Wave.IsLaser and Wave.IsBigLaser | `Wave.IsLaser`, `Wave.IsBigLaser` | `ares-wave-laser.txt` (window shots) | tested |
| Pay Ares Money.DrainAmount every Money.DrainDelay frames of the weapon's remaining active time (none at the start or the end) while a charge-drain weapon is active; a payment the house cannot afford ends the weapon with its charge empty | `Money.DrainAmount`, `Money.DrainDelay` | `ares-money-drain.txt` | tested; matches real Mental Omega runs (drA to drE) |
| Fire an `SW.AutoFire=yes` weapon of a player's on the frame it becomes ready, not at the next half-second check; Mental Omega's spawner structures (Strength 10, damaged by their own opening animation) outlive their 9-frame delivery charge only with this and a 5-frame wait before an Ares-rules building's opening animation first damages it | `SW.AutoFire` | `mo-spawner-grid.txt` | tested; matches the real game's bracketed timing (FINDINGS section 13) |
| Let `SW.AIRequiresHouse` pass an empty cell, so the `ParaDrop` and `DropPod` modes, which pick only empty cells, still fire | `SW.AIRequiresHouse` | `ai-super-paradrop-house.txt` | tested; the real game was not run |
| Unfold a `Deployer=yes` vehicle that also has `DeploysInto` (Mental Omega's Scorpion Miner, Quad and Boid) instead of firing its area weapon; `Deployer` is not an Ares key, and a plain Deployer vehicle still fires | `Deployer`, `DeploysInto` | `mo-deployer-deploys-into.txt` | tested; whether the real game does this is on the reference-run queue |
| Replace destroyed structures with Ares Rubble.Destroyed | `Rubble.Destroyed`, `Rubble.Destroyed.Owner`, `Rubble.Destroyed.Strength`, `Rubble.Destroyed.Remove`, `Rubble.Destroyed.Anim` | `tests/objectkeyrules`, `ares-rubble-destroyed.txt` | tested |

## Not yet built or tested

### Build step for batches 1 to 12

The work is on branch `ares-complete` in the worktree `src-agent31`, on top of `gedo-test`; build into `build-agent31`. Nothing from the commits marked "not built" has been compiled or run. To do the build step:

1. List the commits with `git log --oneline gedo-test..HEAD` from `src-agent31`; the table under [Done](#done) gives each one's tags and tests, and the commits whose subject starts with "Fix" are review fixes to earlier ones in the same range.
2. Build both supported configurations as [`docs/BUILDING.md`](../BUILDING.md) describes. Spots that only a compiler can confirm: the `std::optional<RGBClass>` members of `UIDialogColorsType` and the temporary passed to `UITextColorScope`; the `UIControlKind` enum carried in `edit.h`, `list.h` and `drop.h`; `ListClass::ColorKind`, a default member initialiser in a class whose copy constructor lists its members; the `static` `Caption_Side` and `Announce_Detected` helpers in `tactical.cpp` and `techno.cpp`; the new `converter` pointer in `Simple_Text_Print`; the `AnimTypes[named]` index by enum in `infantry.cpp`; the `TechnoTypeClass const *` save of `ClonedAs`; `TGet_Class` on the `const` warhead and animation pointers in `rules.cpp` and `tiberium.cpp`; the new last argument of `CnCNet_Settle_Match`; the `static_cast<UnitClass const *>` in `fly.cpp` and `slaveman.cpp`; `Strength` arithmetic in `FootClass::Tiberium_Heal`.
3. Run the unit tests. The ones this work adds to or creates: `tests/economyrules`, `tests/warheadrules`, `tests/objectkeyrules`, `tests/ivanrules`, `tests/loadscreenrules` (new), `tests/productionrules`, `tests/tunnelnet`, `tests/prismrules`, `tests/uicolors` (new), `tests/campaignlist` (new) and `tools/tests/test_tag_progress.py`; `tests/projectilerules` gained a `Rotating_Frame` check; `tests/cncnet` must pass unchanged.
4. Run the new autotests: `git diff --name-only --diff-filter=A gedo-test..HEAD -- tests/autotest` lists them (about 70 scripts with their `.ini` overlays and mod folders). Each script's `Run:` line gives its map, mod folder, country and log filter, and its `Expected:` lines say what to look for. Their cells and frames were picked without running the game, so a script whose objects land on a blocked cell may need a new cell before its result means anything.
5. Run the regress suite against `regress/expected-dev`. The expected change is none to the existing logs: every row of the table below keeps stock data on its old path. The regress runner also picks up the new scripts from their `Run:` lines, so new logs appear for them; record those as the new expected logs once their `Expected:` lines hold. A changed existing log points at one of the rows below.
6. Run `python manual/tools/manage.py check` once; `update` passed after every commit, but `check` was not run.
7. Screenshot checks of the batch 12 drawing, each against a mod or a UI file that sets the key: `Color.*` in the options, skirmish and load dialogs (edges, text, selected entry, disabled text); `CameoPalette` and `SidebarPalette` on the sidebar and over a producing structure; `GraphicalText.Image` and `.Palette` on a won and a lost mission; `Message.Color` for a superweapon message; the campaign list at `CampaignListSize` 3, 10 and 14 with and without a `Summary`.
8. Then the black-box comparisons with the real game listed under [Parts of done features still missing](#parts-of-done-features-still-missing) and in the notes above them.

Batch 12 (the interface keys) was written the same way, with no compiler, game or screen capture. Builds and game runs were paused while the commits marked "not built" above were written. Each needs a build, its unit tests, its autotest run and a recorded regress log; the autotest scripts' cells and frames are unverified. The save revision is 155 from the first of them; the later commits add saved members within that revision.

### Stock paths to check after the build

These edits touch code that stock rules run. Each must give the same result as before with stock data; the regress logs under `regress/expected-dev` are the check.

| Path | Before | After, with stock data |
|---|---|---|
| Giant squid cull (`ParasiteClass::Update_Squid`) | Culls when the victim's strength is above 0 and its health ratio is at most `ConditionRed`, or, for an elite squid, above `ConditionRed` and at most `ConditionYellow`. No random number is drawn. | `TechnoClass::Is_Culled_By`: strength above 0, then the rank's threshold. Stock warheads set no `Culling.*` key, so a rookie or veteran squid uses 0 (ratio at most `ConditionRed`) and an elite one -1 (ratio at most `ConditionYellow`), the same victims. The chance is 100, so no number is drawn. |
| Culling on other weapons (`TechnoClass::Take_Damage`) | Not present. | Skipped: `Are_Ares_Rules()` is false, and it is the last but one test, after `IsCulling`; the squid's own hits are also skipped by `ParasiteEatingMe`. |
| Berserk reload (`TechnoClass::Fire_At`) | `Rearm_Delay * Rule->BerserkROFMultiplier`. | `Type_Or_Rule(TClass->BerserkROFMultiplier, ...)`: the type value is -1 when unset, so the rules value, the same number. |
| Psychedelic warhead immunity | `Is_Immune_To_Psionics()`. | `Is_Immune_To_Berserk()`: with no `ImmuneToBerserk` it returns `Is_Immune_To_Psionics()`. |
| Promotion (`TechnoClass::AI` rank block) | `CurrentRank = rank`. | `Convert_On_Promotion` returns at once, as stock types set no `Promote.*Type`; nothing else changes the experience between the read of `rank` and the store, so `CurrentRank` gets the same value. `Promote.IncludePassengers` is no. |
| Prism towers | Stock network. | Every Ares branch needs `Uses_Ares_Prism()`, which needs `Are_Ares_Rules()`; `Laser_Zap` takes the stock branch. |
| Radiation beam and eruption colour | `HasBeamColor ? BeamColor : fallback`. | `Rad_Beam_Color`: `Beam.IsHouseColor` is no, so the same expression. |
| Wave colour (`WaveClass::WaveClass`) | Custom colour when `Wave.Color` or `Wave.Intensity` is set. | `Wave.IsHouseColor` is no, so `has_color` equals `HasWaveColor` and the values match. |
| Laser waves, the 240-lepton minimum and wave reversal (`WaveClass::WaveClass`, `TechnoClass::Start_Beam_Effects`) | Only sonic and magnetron waves exist, and only they are checked. | A laser wave needs `Wave.IsLaser` or `Wave.IsBigLaser`, so stock weapons still make only sonic and magnetron waves and the checks reach the same waves. |
| Structure ruins (`BuildingClass::After_Destruction`) | `LeaveRubble` ruins and the crate. | `Has_Rubble_Destroyed()` is false for stock types, so the same ruins and crate, and no structure is placed. |
| Bomb icon frame | `Icon_Frame(..., Rule->IvanIconFlickerRate, ...)`. | The weapon's `IvanBomb.FlickerRate` is -1, so the rules value through `Type_Or_Rule`; the unflickered path needs it at 0. |
| Airstrike abort sound | `Rule->AirstrikeAbortSound`; the autotest line logs it. | No type sets `VoiceAirstrikeAbort`, so the same sound and the same log number. |
| Infantry damage | Prone damage only. | The `Damage.Deployed` branch needs a value other than 1.0. |
| Selling at a UnitSell dock (`FootClass::Can_Demolish`) | Docked vehicle or aircraft can be sold. | `UnsellableAtDock` is -1 and `UnitsUnsellable` no, so the extra test passes. |
| Blasts reaching flyers (`Collect_Flying_Hits`) | Height above the ground against `DamageAirThreshold`. | `DamageAirConsiderBridges` is no, so the height is unchanged and `Map[cell]` is not read. |
| Healing cursor | Disallowed cursor. | The `InfantryHeal` branch needs `Are_Ares_Rules()`. |
| Keyboard commands | No Dump Types, Dump AI Base Plan or Map Snapshot. | Three more commands in the keyboard options, with no default key. The dumps only write to the debug log; Map Snapshot writes a map file to the user folder and prints a message. This is the one visible change with stock data. |
| Self-cloaking (`Should_Uncloak`, `Is_Ready_To_Cloak`) | Cloak and generator tests only. | `Is_Self_Cloak_Blocked` is false: `Cloakable.Deployed` and `Cloakable.Powered` are no on every stock type. |
| Type select (`Select_Same_Types`) | The type's select group. | The deployed forms are added only under `Are_Ares_Rules()`. |
| Factory plant price (`HouseClass::Plant_Cost_Multiplier`) | The product of the plants' bonuses. | `Scaled_Plant_Bonus` returns the product unchanged at the default `FactoryPlant.Multiplier=1.0`. |
| Split bomblet targets (`BulletClass::Split`) | Every locked object within five cells. | `RetargetSelf` is yes, so the firer is not skipped and the random numbers are drawn as before. |
| Loading screen text colour | `AlliedLoad`/`SovietLoad` by CD number or side. | The Ares choice needs `Are_Ares_Rules()`; stock MISSIONMD.INI sets no `LoadScreenText.Color`. |
| Spied radar reveal (`End_Radar_Reveal`, `Update_Units_Revealed_To`) | The reveal set is rebuilt from the house's spied structures. | It starts from `KeptRevealedTo`, which only a `SpyEffect.KeepRadar` structure fills, so it is empty. |
| Electric bolt sparks (`EBoltClass::Fire`) | `Rule->DefaultSparkSystem` at the bolt's end. | No weapon writes `Bolt.ParticleSystem`, so `Fire_For_Weapon` passes `Rule->DefaultSparkSystem` and the same system starts. `Fire` has no other caller. |
| Ivan bomb planting and ticking (`Plant_Bomb`, `TechnoClass::AI`) | Every bomb is a time bomb. | `IsDeathBomb` is false: no stock weapon writes `IvanBomb.DeathBomb*` (and gamemd plants only time bombs), so the timer, the icon frame and the "bomb planted" log line are unchanged. |
| Bomb detonation by hand (`Can_Detonate_Bomb`) | Weapon `IvanBomb.CanDetonateTimeBomb`, then `CanDetonateTimeBomb`. | The new death-bomb branch needs `IsDeathBomb`, so the same. `CanDetonateDeathBomb` is now read but no stock bomb uses it. |
| Warhead ripple (`Explosion_Damage`) | `IonBlastClass::Ripple` for every warhead. | Taken only when `IsIonCannon` is false, which it is for every stock warhead, so the same call. |
| Ion cannon superweapon and trigger blast (`IonBlastClass::AI`) | `Rule->IonBlast`, `IonBeam`, `IonCannonDamage` and `IonCannonWarhead`. | The blast's `Warhead` is NULL, so the same rule values; the new log line needs a warhead. Two guards are new: an unset `IonBlast` or `IonBeam` now plays nothing where `AnimClass` was given NULL, and an empty `SplashList` plays nothing on water where it read out of range. `Explosion_Damage` and `Combat_Lighting` with a NULL warhead already did nothing, so skipping them changes nothing. |
| Ion blast rocking (`Rock_Occupier`) | Voxel units are rocked. | The new test needs a warhead, so the same. |
| Carryall pickups (`AircraftClass::Can_Tote`) | `Totable` decides. | `Totable` still decides first; `Carryall.SizeLimit` is -1 and `Carryall.Allowed` unset, and the Organic, NonVehicle and parasite-inside refusals need `Are_Ares_Rules()`. Stock rules have no `Carryall=yes` aircraft. |
| Chain reaction debris (`AnimClass` start) | `abs(Scen->RandomNumber) % 3 == 0`, only for a tiberium with `Debris`. | `Debris.Chance` is 33, so the same expression, still after the `Debris` test. The new `chainreaction` autotest line needs a `TiberiumChainReaction=yes` animation, which the stock rules do not have. |
| Relative damage on objects (`Apply_Damage_Modifiers`) | The share computed in place. | `WarheadRules::Relative_Damage`, the same expression moved into a helper. |
| Relative damage with no percentage (`Apply_Damage_Modifiers`) | Returned `RESULT_NONE` (false) from the bool, so the hit went on at 0 damage and the unforced minimum made it 1. | Returns true, so `Take_Damage` refuses the hit. Needs `RelativeDamage=yes`, which no stock warhead sets, so stock logs are unchanged. |
| Terrain damage (`TerrainClass::Take_Damage`) | The shot's damage. | The relative branch needs `RelativeDamage=yes`, which no stock warhead sets. |
| Bridge damage (`Bridge_Takes_Hit`, `Damage_Bridge_Span`) | No roll and four tries for the IonCannonWarhead. | `Is_Bridge_Absolute_Destroyer` gives the same answer: no stock warhead writes `BridgeAbsoluteDestroyer`. |
| Waiting projectile (`BulletClass::AI`) | Waits for its animation, then goes off. | The follow and the retarget need `PreImpactAnim.Moves`; the NUKE warhead's NUKEBALL wait is unchanged. |
| Hunter seeker flight (`FlyLocomotionClass`) | `[General]` `HunterSeeker*` values. | `Hunter_Seeker_Setting` returns the rules value: the type keys are -1. Stock rules have no hunter seeker. |
| Drop pod squad (`SuperClass::Drop_Pods`) | Size from `DropPodInfantryMinimum/Maximum`, soldiers E1 or E2 at a coin flip. | The Ares names alias the same numbers and are not in the stock rules; with no `DropPodTypes` the parsed list is empty, so the same draws in the same order. |
| Harvester ore scans (`UnitClass::Do_MISSION_HARVEST`, `SlaveManagerClass`) | `[General]` scan distances in leptons, divided to cells. | `EconomyRules::Harvester_Cells` divides the same value by 256 when the type key is -1, which no stock type writes. |
| Refinery reach (`Do_MISSION_HARVEST`) | `ChronoHarvTooFarDistance` or `HarvesterTooFarDistance`. | The same pick, through `Type_Or_Rule` with an unset type key. |
| Slave miner wake-up (`Should_Wake_Up`) | Idle longer than `SlaveMinerKickFrameDelay`. | `Kick_Due` compares the same way while `Harvester.KickDelay` is unwritten. |
| Tiberium chain reaction (`AnimClass::Start`) | `TiberiumExplosionDamage` with the C4Warhead. | The tiberium keys are unset, so the same damage and warhead. |
| Explosive overlay (`Explode_Barrel`) | Any blast sets it off. | The threshold check needs `OverlayExplodeThreshold` above 0. |
| Spy effects (`Custom_Spy_Effect`) | No sabotage. | Needs `SpyEffect.Custom=yes` and a nonzero `SpyEffect.SabotageDelay`. |
| Foot cell arrival and update (`FootClass::Per_Cell_Process`, `FootClass::AI`) | No tiberium damage or healing. | The flag is set and the heal runs only with `TiberiumDamageEnabled=yes` or `TiberiumHealEnabled=yes`, which no stock rules write; stock `TiberiumProof=yes` and `[General]` `TiberiumHeal` are read only on those paths. |
| Foot destruction (`FootClass::Take_Damage`) | No tiberium left. | The spill needs `TiberiumRemains=yes`, or `TiberiumHealEnabled=yes` with a `TiberiumHeal=yes` type; stock has neither. |
| `[General]` `TiberiumTransmogrify` | No starting value (uninitialised memory). | Starts at 0; stock rules write 40, and only tiberium damage reads it. |
| Harvester death (`UnitClass` explosion) | The 1.5-cell C4Warhead blast with `TiberiumExplosive=yes`. | Unchanged without Ares rules; stock rules write `TiberiumExplosive=no`, so the branch never runs. |
| Cloning (`Release_Clones`) | A copy of the product. | The same type while `ClonedAs` is unset. |
| Damage sparks and smoke (`TechnoClass`) | Cyborg sparks; Spark and Smoke systems from `DamageParticleSystems`. | No stock type writes `DamageSparks` or the two lists, so the same systems and draws. |
| Animation particles (`AnimClass::Start`) | Particles on the centre. | No scatter and no extra draw while both ranges are 0. |
| Capture (`Change_Owner`) and `Can_Build` | Factories' first owners only. | The plan list stays empty without `FactoryOwners.Permanent`. |
| Computer country pick (`Assign_Houses`), skirmish Random, CnCNet Random seats (`CnCNet_Settle_Match`) | One roll over the Multiplay=yes countries. | No stock country writes a weight, so every weight is 1 and `Weighted_Index` returns the roll itself: the same draw and the same country. The CnCNet settle function takes the weights as a new last argument with an empty default, so its unit tests are unchanged. |
| House low power (`HouseClass::AI`) | `DamageTime` counts down and is never read. | It is read and reset only with `Degrade.Enabled=yes`. |
| Target scan of civilians (`Passes_Before_Disguise_Roll`) | Passive houses' objects and insignificant units are refused. | `Is_Repelled_Civilian` is the last test of each condition and returns false with `AutoRepel` and `PlayerAutoRepel` off; it draws no random number. |
| Detection lines (`TechnoClass::Update_Radar_Position`) | The enemy-sensed radar event only. | The line and the `SensorArray.Warn` test both need `Are_Ares_Rules()`; `SensorArray.Warn` defaults to yes, and `Speak_Eva` says nothing for a line the announcer file lacks. |
| Electrocution death (`InfantryClass::Take_Damage`, `InfDeath=5`) | The second entry of `[Animations]`. | `InfantryElectrocuted` is unset in stock rules and the `ELECTRO` search needs `Are_Ares_Rules()`; the shipped second entry is `ELECTRO` itself. |
| Rotating projectile frame (`BulletClass::Shape_Number`) | The facing's frame. | `AnimLength` defaults to 1, and `Rotating_Frame` returns the facing for a length of 1. |
| Superweapon message colour (`SuperWeaponKeys::Message_Scheme`) | The firer's scheme with `Message.FirerColor`, else the local player's. | An empty `Message.Color` takes the same two branches. |
| Sidebar and structure cameos (`StripClass::Draw_It`, `Draw_Overlays`) | `CameoDrawer`. | `Cameo_Palette_Drawer` returns `CameoDrawer` for the empty `CameoPalette` and `SidebarPalette` of stock types. |
| Dialog boxes and control text (`Draw_Box`, `Simple_Text_Print`, gadget draws) | Scheme colours. | Every `Color.*` is unset without a UI file that names it, so no edge, text or fill colour changes; stock UI files set none. |
| Won and lost banners (`Tactical::Caption_Art`, `Draw_Screen_Text`) | `GRFXTXT.SHP` through `GrfxTxtDrawer`. | An empty `GraphicalText.Image` and `.Palette` keep both; the art is read once as before. |
| Campaign list (`UI_Campaign_State`, campaign view) | Non-debug campaigns, the screen's own list and dialog height. | `ShowDebugCampaigns` is no, no campaign has a `Summary`, and `CampaignListSize` is 0, so the entries and both heights are unchanged. |
