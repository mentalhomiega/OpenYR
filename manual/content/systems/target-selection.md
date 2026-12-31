---
title: Target selection and threat rating
summary: "How objects pick targets on their own, which candidates they reject, and how per-type threat coefficients score the rest."
category: combat-targeting
keys:
  - AA
  - AG
  - AttackCursorOnFriendlies
  - AttackFriendlies
  - AV
  - ComputerBaseDefenseResponse
  - DefaultToGuardArea
  - ElitePrimary
  - EnemyHouseThreatBonus
  - FireSupress
  - GuardArea
  - GuardRange
  - HasStupidGuardMode
  - IsThreatRatingNode
  - IsWebImmune
  - LegalTarget
  - Mechanic
  - MyEffectivenessCoefficient
  - MyEffectivenessCoefficientDefault
  - NoAutoFire
  - NoThreat
  - OmniHealer
  - PlayerReturnFire
  - Primary
  - Retaliate
  - Secondary
  - SpecialThreatValue
  - Supress
  - TargetDistanceCoefficient
  - TargetDistanceCoefficientDefault
  - TargetEffectivenessCoefficient
  - TargetEffectivenessCoefficientDefault
  - TargetSpecialThreatCoefficient
  - TargetSpecialThreatCoefficientDefault
  - TargetStrengthCoefficient
  - TargetStrengthCoefficientDefault
  - ThreatPosed
  - Verses
  - WebDuration
  - Webby
related:
  - type: enum
    id: MissionType
  - type: enum
    id: QuarryType
  - type: system
    id: veterancy
---

## Missions in brief

Anyone already writing mission sections in a rules file can skip to [the five stages](#the-five-stages).

A **mission** is what an object is doing at this moment: guarding, moving toward a destination, hunting, harvesting, selling itself. Every object on the map is in exactly one, and the [mission](/reference/enums/mission/) page lists them all. A player order, a team script, a trigger action and the engine's idle handling all work by putting an object into a mission. Nothing below depends on how the object got there.

Each mission has a rules section named after it, such as `[Guard]`, `[Area Guard]`, `[Hunt]` or `[Harmless]`. Its settings apply to every object in that mission, whatever the object's type, so a mission section changes a behavior for all of them at once. A mission with no section keeps the engine's values.

Four mission settings affect the decisions on this page and on [engineers, capture and sabotage](/systems/capture/).

| Setting | What it decides for an object in that mission |
| --- | --- |
| [`NoThreat`](/keys/nothreat/) | At `yes`, no other object's scan will [accept it as a candidate](#why-a-candidate-is-rejected). The candidate's mission decides this, not the scanning object's |
| [`Retaliate`](/keys/retaliate/) | At `no`, damage never makes it [turn on its attacker](#retaliation) |
| [`Scatter`](/keys/scatter/#scope-mission-behavior) | At `no`, the object does not scatter from a threat. On this page, that stops an object [refused retaliation](#retaliation) from stepping aside |
| [`Rate`](/keys/rate/#scope-mission-behavior) | The fraction of a minute between one servicing pass of the mission and the next |

Written out, one mission section looks like this.

```ini title="rules.ini"
[Harmless]
NoThreat=yes
Retaliate=no
Rate=.5
```

A vehicle, infantryman or structure checks its target on every frame while it is on no team and has no destination. When the target has moved to another [movement zone](/glossary/#movement-zone), as an aircraft that flies off over water has, a vehicle or infantryman goes after it. It drops the target when it cannot. In Ares rules, which declare [armor types](/systems/armor-types/), one in Guard stays at its post and drops the target once its weapon no longer reaches it.

An object in Harmless is passed over by every scan, does not turn on an attacker, and has its mission serviced about twice a minute. It stays harmless only until an attacker damages it. An object outside a team then returns to its idle mission unless the section also sets [`Zombie=yes`](/keys/zombie/).

## The five stages

An object scans for a target only when its current mission calls for a scan. Five stages then produce one target, and each stage narrows what the next one sees. The first stage decides whether there is a scan at all, and only the last one scores anything.

| Stage | What it decides |
| --- | --- |
| Mission | Whether to scan, the point to scan from, and which kinds of target are wanted |
| Object kind | Rewrites those kinds from the object's weapons and role |
| Scan | Walks rings of cells outward from the scan point, or walks every object on the map |
| Cell | Offers at most one occupant per cell |
| Candidate | Rejects what may not be attacked, then scores what is left |

The object takes the chosen candidate as its target. Retaliation is a separate path that never scans.

An object whose type sets [`AttackFriendlies=yes`](/keys/attackfriendlies/) skips the ally row on its own scans, the way a berzerk object does. [`AttackCursorOnFriendlies`](/keys/attackcursoronfriendlies/) leaves the scans alone and only gives the player's selected object the attack cursor over allies.

## When an object scans

### Mission entry points

The table lists every mission that scans. The last two rows are team missions, in which one member scans on the team's behalf. A mission not in this table **never scans**. An object in one gets a target only by being given one or by retaliating.

The middle column gives each scan's shape and reach. A *ring* scan walks whole rings of cells outward from a point and stops at the radius named; [the next section](#scan-radius) gives the three radii. A *whole map* scan walks every object instead and has no radius.

| Mission | Scan | Notes |
| --- | --- | --- |
| Guard | Ring, guard radius | The opportunity scan below runs on this mission once the targeting timer has run out. The guard mission itself takes no target. A human-owned engineer never runs it. An aircraft seldom reaches this scan. It attacks a target it already holds, returns to idle handling at cruising height, and does not scan while landed unless it is docked. A human-owned aircraft scans only while airborne. A computer-owned aircraft first looks for the nearest enemy vehicle within 11 cells of it that lies outside its owner's base and is not cloaked, and attacks it without scanning. Only vehicles on a bridge deck are found, so a vehicle on the ground is never picked |
| Guard area | Ring, area radius, from the home position | Runs only while the object has no target and its [targeting timer](#the-targeting-timer) has run out |
| Patrol | Ring, patrol radius, from the object, then re-scanned from the patrol cell | An aircraft on patrol with ammunition left runs only the first scan |
| Move | Ring, weapon range, only as the opportunity scan below the table | A move order has no scan of its own. An object scans on the move only when the opportunity scan admits it, by its type or as a member of an aggressive team |
| Hunt | Whole map | Outside campaigns, an aircraft first scans for Tiberium processors alone (objects whose type sets a nonzero [`Storage`](/keys/storage/)), then scans again without that restriction |
| Rescue | Whole map | The result is kept only when it lies within 1.5 times the area radius of the spot where the mission began |
| Guard, on an armed building | Ring, guard radius | The opportunity scan below runs on the building once the targeting timer has run out. The guard mission queues an attack only while the building holds a target, and queues none for an EM pulse cannon or a building that holds a chemical missile |
| Team attack | Whole map | The team mission's [Quarry](/reference/enums/quarry/) sets the kind of target. A TeamType with [`OnlyTargetHouseEnemy=yes`](/keys/onlytargethouseenemy/) considers only its house's declared enemy |
| Team patrol | Ring, guard radius | The team leader scans every [`PatrolScan`](/keys/patrolscan/) minutes |

On the Guard opportunity scan, an infantry or vehicle that is not an engineer checks its current target first. A target that an opportunity scan chose is dropped once the chosen weapon can no longer fire at it or reach it, and the object scans for another. A target given any other way is kept.

An armed vehicle, infantryman or aircraft whose type sets [`OpportunityFire=yes`](/keys/opportunityfire/) also scans while it is on a Move or Harvest mission, whoever owns it. Each time its [targeting timer](#the-targeting-timer) runs out, it drops a target of its own choosing that has left its weapon's range and, with no target, takes the best one in range, so it fires on the move without leaving its route.

A computer's armed object on a Move mission scans the same way while it holds no target, if it is a member of an [aggressive](/keys/aggressive/) team that is not a [`Suicide=yes`](/keys/suicide/#scope-teamtype) team. Its type's `OpportunityFire` setting does not matter for this scan. A move order gives no other scan: an object that is not on this list never scans on the move.

An object takes no target on its own, so it runs none of the Guard, Guard area or opportunity scans, when any of these holds, whoever owns it:

- its type sets [`CanPassiveAquire=no`](/keys/canpassiveaquire/);
- it has no weapon;
- it is a slave, or it is warping a target out with a temporal weapon;
- it is an occupiable structure with no occupant;
- it is an engineer under a human owner;
- its capture control is spent.

The aggressive team scan above still runs for a type with `CanPassiveAquire=no`. Such an object still attacks targets it is given, and the Hunt and team scans still run.

On the Guard mission, an object whose type does not set `OpportunityFire=yes` also runs no scan while the weapon it is about to use is an [`AreaFire=yes`](/keys/areafire/#scope-weapontype) second weapon. A dug-in Desolator and a dug-in Yuri therefore take no target of their own.

Two more conditions stop a scan before it starts. Either is enough, and each applies only to a human-owned object:

- [`NoAutoFire=yes`](/keys/noautofire/) on the object's type;
- [`DeployToFire=yes`](/keys/deploytofire/) on a vehicle.

[`CanPassiveAquire.Guard=no`](/keys/canpassiveaquire.guard/) stops the scan of an object of that type on the Guard mission, and [`CanPassiveAquire.Cloak=no`](/keys/canpassiveaquire.cloak/) does the same for an object that can cloak. Neither stops the Guard area scan.

### The targeting timer

The Guard, Move and Harvest opportunity scans and the Guard area scan wait for the targeting timer. The timer starts at 45 frames when the object is created. Each of those scans that runs restarts it, and so does each Hunt scan: an area scan with [`GuardAreaTargetingDelay`](/keys/guardareatargetingdelay/) frames, and the others with [`NormalTargetingDelay`](/keys/normaltargetingdelay/) frames, each plus a random 0 to 2, whether or not the scan finds a target. When the object's target is removed or changes owner while more than 10 frames remain, the timer restarts with a random 4 to 8 frames, so the next area scan comes soon. The same happens when a soldier has finished its [deploy](/keys/deployer/) animation.

### Scan radius

Three scan radii are derived from [`GuardRange`](/keys/guardrange/), the object type's guard distance in [cells](/glossary/#cell). The mission table above says which one a mission uses.

| Radius | Value |
| --- | --- |
| Guard | `GuardRange`, when it is not zero and the object is not an engineer. Otherwise the object's weapon range, as described below |
| Area | Twice `GuardRange`, or twice the longer weapon range when `GuardRange` is zero. At most 16 cells |
| Patrol | The same figure as the area radius, but kept between 7 and 16 cells |

The scan walks that many whole rings of cells.

When the guard radius falls back to weapon range, the scan changes in two ways:

- It walks as many rings as its weapon range, in whole cells, plus one and any whole cells of [`AirRangeBonus`](/keys/airrangebonus/). A type with a [`TurretCount`](/keys/turretcount/) above `0` that is not a gattling type uses the range of its current turret's weapon, so a gunner vehicle scans out to the weapon its passenger's [`IFVMode`](/keys/ifvmode/) names, or its first weapon when empty. Any other object uses the longer of its first two weapon ranges. An object with no weapon at all therefore scans only the cell it stands in.
- Each candidate must also pass a range test. An object with a primary weapon accepts a candidate only within range of the weapon it would choose against it. An object with no primary weapon accepts a candidate within `GuardRange`.

When `GuardRange` is not zero, the guard radius replaces the weapon test. A candidate inside it is not checked against the weapon's range, and one beyond it is rejected even when the weapon reaches it. The stock Dreadnought (`DRED`) shows the effect: its `GuardRange` is 10 cells, its `DredLauncher` reaches 25, and its `CanPassiveAquire=no` means it takes no target on its own while guarding.

A healer is an object whose weapons average negative damage, such as a medic. In Guard, a healer scans a fixed 2 cells, whatever the radius rules above give.

:::caution[`GuardRange` is also a fence connection distance]
A [`LaserFencePost=yes`](/keys/laserfencepost/) building uses `GuardRange` as the number of cells it searches in each of the four cardinal directions for the next post, and treats anything below one cell as one. A [`FirestormWall=yes`](/keys/firestormwall/) type uses it as the number of cells a placed section searches for another section to join. Both round it down to whole cells, so changing `GuardRange` on those types changes how far a fence run reaches.
:::

An unarmed building never scans. [`HasStupidGuardMode=yes`](/keys/hasstupidguardmode/) goes further: it ends an unarmed building's Guard processing outright. A repair bay with this setting no longer hands off a waiting unit, and a weapons factory no longer clears its exit.

An idle object settles into either Guard or Area Guard, and Area Guard is the mission that scans at the area radius. What sends an idle object to Area Guard depends on its kind:

- A computer-owned infantry outside a team takes Area Guard once its house's [`IQ`](/keys/iq/) reaches the [`GuardArea`](/keys/guardarea/) level in `[IQ]`, provided it is armed, an engineer or a vehicle thief. Other unarmed infantry take Guard, and so does every infantry below that level.
- A human-owned infantry takes Area Guard only through the `GUARD_AREA` ability, and only while it is outside a team.
- An armed vehicle outside a team takes Area Guard once its house reaches that `IQ` level, or whenever it holds the `GUARD_AREA` ability. The `IQ` test does not check who owns the vehicle, so a human house whose scenario gives it that `IQ` sends its idle vehicles to Area Guard as well.
- An armed aircraft takes Area Guard while it is computer-owned and outside a team, whatever its house's `IQ`.

## What each kind of object considers

Before the scan runs, the kind of object doing the looking rewrites the list of wanted target kinds.

When the mission asks for no particular kind, an infantry or a vehicle fills the list from its weapons, one weapon slot at a time. A vehicle with a [`TurretCount`](/keys/turretcount/) that is not a gattling type fills the list from its current turret's weapon alone.

| Projectile setting | Target kinds added |
| --- | --- |
| [`AV=yes`](/keys/av/) | Vehicles only. `AA` and `AG` on the same projectile add nothing |
| [`AA=yes`](/keys/aa/) | Aircraft |
| [`AG=yes`](/keys/ag/) | Infantry, vehicles and buildings |

An aircraft does not fill the list from its weapons, so the kinds its projectile would add never reach its scans. A scan that names no kind finds nothing for an aircraft.

Each kind of object then changes the list further. The row that applies is the one for the object doing the looking, not the one being looked at.

| Object | Changes |
| --- | --- |
| Anything that moves | Adds no kind beyond its weapons' kinds. A list that names no kind and gets none from the weapons stays empty, so the scan finds nothing. A vehicle whose only weapon is anti-air therefore scans for aircraft alone |
| Anything that moves, under a scan restriction | An area scan becomes a range scan. The restriction starts when the object stops because its path is completely blocked while its target is out of range. In a team, every member gets it. It lifts as soon as a scan finds nothing |
| Infantry | See below |
| Vehicle | A human-owned `DeployToFire=yes` vehicle finds nothing. Otherwise only the weapon fill applies |
| Building | Adds what both weapon slots can attack, even when the mission already named a kind. A human-owned building drops buildings from the list. A building always runs a ring scan, never a whole-map scan |

Infantry make the most changes. They apply in this order:

- A computer-owned [`Engineer=yes`](/keys/engineer/) infantry goes straight for its house's recapture target when that building is within 15 cells, without scanning. Otherwise its scan is limited to capturable buildings.
- A [`VehicleThief=yes`](/keys/vehiclethief/) infantry already heading for a vehicle within 15 cells that is not [`IsTrain=yes`](/keys/istrain/) keeps that vehicle as its target, without scanning.
- An unarmed infantry that is neither [`Infiltrate=yes`](/keys/infiltrate/) nor `VehicleThief=yes` finds nothing. [`C4=yes`](/keys/c4/) and `Engineer=yes` both imply `Infiltrate=yes`. An unarmed vehicle thief looks for vehicles, never buildings or aircraft.
- An infantry whose primary weapon has an organic warhead considers only infantry. A warhead counts as organic when its [`Verses`](/keys/verses/) percentages against `medium` and `wood` armor are both exactly `0%`; no setting marks it directly. This is what confines a dog to infantry. A healer's list is replaced by the healer rule below, so this rule never decides what a healer treats.
- A computer-owned `C4=yes` infantry, or one holding the `C4` ability, adds buildings.
- A [`Thief=yes`](/keys/thief/) infantry considers only capturable buildings that have a nonzero `Storage`.

The organic rule does not undo a team attack's [Quarry](/reference/enums/quarry/). A quarry that names a kind of building, such as power plants or factories, still reaches buildings.

Two more rules apply after these, to infantry and vehicles:

- A healing infantry or vehicle considers only damaged allies of the kinds it mends. An infantry mends infantry and a vehicle mends vehicles; [`Mechanic=yes`](/keys/mechanic/) switches that to vehicles and [`OmniHealer=yes`](/keys/omnihealer/) to both. In a mod that uses Ares, a healer with neither key mends [both kinds, as far as its weapon's `Verses` allow](/systems/repair/#healing-weapons-in-ares-mods).
- An engineer, whoever owns it, never considers infantry or vehicles.

## Why a candidate is rejected

The engine tests each candidate against these rows in order and rejects it at the first row that matches. A rejected candidate is not scored.

| Rejected when | Detail |
| --- | --- |
| The candidate is in [limbo](/glossary/#limbo), or already at zero strength | |
| The weapon chosen against it refuses to fire at it outright | The chosen weapon's fire check returns a refusal for this candidate, such as an airborne candidate when that weapon's projectile is `AA=no`. Range is not part of this check, so an out-of-range candidate passes it |
| It is cloaked, its cell is not sensed by this house, and it belongs to another house | |
| It has not yet entered the playable area | Reinforcements still crossing in from off the map are not targeted. An object enters the playable area when it is placed inside it, or when it reaches a cell center inside it. A [BalloonHover](/keys/balloonhover/) object also enters it while it hovers over such a cell. The object keeps that status, even after it moves out again, until it is placed again or the local area changes |
| Its current mission sets [`NoThreat=yes`](/keys/nothreat/) | |
| It is more than 20 leptons below ground level | A cell is 256 leptons across |
| It is in a different [movement zone](/glossary/#movement-zone) | A ring scan tests the cell and a whole-map scan tests the candidate. Neither test runs for a range scan, or when the scanning object is a building or an aircraft |
| It is an ally | Unless this object's type sets [`AttackFriendlies=yes`](/keys/attackfriendlies/), which skips this row, or this object heals or is an engineer and the ally is damaged. A healer also rejects an allied aircraft that is airborne or standing in a building's cell, and an ally of a kind it does not mend. A [berzerk](#berzerk-objects) object skips this row and attacks whatever is near it. Infantry goes berzerk through the [Go Berzerk](/mapping/actions/taction-go-berzerk/) trigger action or [team mission](/mapping/missions/tmission-berzerk/), or from damage when its type is [`Cyborg=yes`](/keys/cyborg/) under [`BerzerkAllowed=yes`](/keys/berzerkallowed/) |
| Harvester immunity is on and its type is listed in [`HarvesterUnit`](/keys/harvesterunit/) | Immunity comes from the multiplayer harvester truce or from a scenario's [`HarvesterImmune`](/keys/harvesterimmune/) setting |
| It is beyond the scan radius | Or, when the scan uses weapon range, out of range of the weapon chosen against it. The distance to an airborne candidate is measured on the ground plane. The distance to a candidate on the ground includes the height of the scanning object, so a hovering jumpjet such as the Kirov reaches ground candidates in a smaller circle than its radius |
| The warhead of the weapon chosen against it does not pick up its armor on its own | By default that takes a [`Verses`](/keys/verses/) figure above `2%`; see [the armor type switches](/systems/armor-types/#switch-forced-fire-retaliation-and-automatic-targeting) |
| This object's type sets [`LandTargeting=2`](/keys/landtargeting/) and the candidate is on the ground in a cell other than water | |
| It is a vehicle disguised as terrain | Unless this object's type sets `DetectDisguise=yes`. A computer house can see through one while it blinks after a shot, on a chance set by its difficulty |
| It is an [`Insignificant=yes`](/keys/insignificant/) object that no mind control holds | A building of a house that is not passive is exempt |
| Campaigns only, when the scanning house is the player's: the candidate is not the player's, the player has never discovered it, and it is not an aircraft | A computer house's campaign scan skips this row |
| It is a building whose type sets [`InvisibleInGame=yes`](/keys/invisibleingame/) | |
| Its kind is not among the wanted kinds | A landed aircraft counts as a vehicle. So does a building that can undeploy into a vehicle, unless it is a construction yard |
| Skirmish and multiplayer only: its house's country sets [`MultiplayPassive=yes`](/keys/multiplaypassive/) | Unless the match lets objects attack neutral houses, or the candidate is a [`CivilianEnemy`](/keys/civilianenemy/) type |
| Its type sets [`LegalTarget=no`](/keys/legaltarget/) | |
| It is an `IsTrain=yes` type and this object is a vehicle thief | |
| It is a [`Disguised=yes`](/keys/disguised/) infantry, or a spy that looks like a friend | Unless this object's type sets [`DetectDisguise=yes`](/keys/detectdisguise/), or [`AIDetectDisguise=yes`](/keys/aidetectdisguise/) is set and the scanning house is computer-controlled |
| The scan asked for civilians | |
| The scan is limited to capturable buildings and this is not a [`Capturable=yes`](/keys/capturable/) building | |
| A human-owned object outside a team is looking at a building that cannot shoot back | That is a building with no weapon in its first slot, or one that poses no threat: its [`ThreatPosed`](/keys/threatposed/) is `0` and no soldier is inside. A vehicle in a tank bunker counts with its own figure. Engineers are exempt, and so is a building that can undeploy into a vehicle |
| This object is an engineer and the candidate is not a building, or is an ally above [`ConditionRed`](/keys/conditionred/), or is an ally that costs nothing | |
| The scan is limited to Tiberium processors and the candidate's [`Storage`](/keys/storage/) is zero | |
| Both stand in bridge cells, and only one of the two is up on the bridge | |
| This object has a web warhead and the candidate is an infantry still webbed for more than a quarter of the warhead's [`WebDuration`](/keys/webduration/) | The secondary slot's warhead is used when it is [`Webby=yes`](/keys/webby/), otherwise the primary slot's |
| This object's type sets `VHPScan=Strong` and the candidate's [estimated health](#estimated-health) is below `1` | |

## The threat score

Each candidate that passes gets a threat score from five coefficients. All five come from the type of the object doing the choosing, never from the candidate's type. Changing one changes what that type prefers, not how other types treat it.

| Setting | Multiplies | Sign |
| --- | --- | --- |
| [`TargetEffectivenessCoefficient`](/keys/targeteffectivenesscoefficient/) | The `Verses` percentage of the candidate's chosen warhead against this object's armor | Positive prefers candidates that can hurt this object |
| [`TargetSpecialThreatCoefficient`](/keys/targetspecialthreatcoefficient/) | The candidate type's [`SpecialThreatValue`](/keys/specialthreatvalue/) | Positive prefers a high `SpecialThreatValue` |
| [`MyEffectivenessCoefficient`](/keys/myeffectivenesscoefficient/) | The `Verses` percentage of this object's chosen warhead against the candidate's armor | Positive prefers candidates this object can hurt |
| [`TargetStrengthCoefficient`](/keys/targetstrengthcoefficient/) | The candidate's current strength as a fraction of its maximum, from `0` to `1` | Positive prefers healthy candidates, negative prefers wounded ones |
| [`TargetDistanceCoefficient`](/keys/targetdistancecoefficient/) | How far beyond weapon range the candidate lies, and zero inside it | Negative penalizes distance; positive rewards distant candidates |

Both effectiveness terms use [`Verses`](/keys/verses/) as a fraction against the relevant [armor class](/reference/enums/armor/).

```text title="threat score, in evaluation order"
threat = ± TargetEffectivenessCoefficient × Verses of the candidate's warhead vs. my armor
       +   TargetSpecialThreatCoefficient × the candidate's SpecialThreatValue
       +   EnemyHouseThreatBonus                        (candidate belongs to the declared enemy)
       +   MyEffectivenessCoefficient     × Verses of my warhead vs. the candidate's armor
       +   TargetStrengthCoefficient      × the candidate's health fraction
       +   TargetDistanceCoefficient      × max(0, distance − weapon range)
       +   100000
```

Every score includes a fixed `100000`. [`EnemyHouseThreatBonus`](/keys/enemyhousethreatbonus/) is a flat addition for a candidate that belongs to the house this house has [declared as its enemy](/systems/base-attacked/#anger-and-the-declared-enemy). The finished score is rounded down to a whole number.

:::caution[Unset coefficients are zero]
All five coefficients, their `[General]` defaults, and `EnemyHouseThreatBonus` are zero unless a rules file sets them. If none is set, every candidate scores exactly `100000`, and the choice depends only on the order in which the scan reaches the candidates. The retail `rules.ini` sets the five `[General]` defaults and `EnemyHouseThreatBonus`, so a mod that replaces that file must set them itself.
:::

:::caution[A candidate already shooting at this object scores lower]
The first term changes sign when the candidate is targeting this object. Of two otherwise identical candidates, the one shooting at something else outscores the one shooting at this object by twice that term. A positive `TargetEffectivenessCoefficient` therefore draws fire toward dangerous candidates that are shooting at somebody else.
:::

:::caution[The distance term acts only outside weapon range]
`max(0, distance − range)` is zero for anything the object can already shoot, so `TargetDistanceCoefficient` does not separate candidates within range. Distance and range are both counted in cells, except in the ground part of a whole-map scan. There, distance is counted in leptons from the scan's center while range stays in cells. Almost every candidate there takes the penalty, about 256 times as strongly as on a ring scan.
:::

### Where the coefficients come from

When a type does not set a coefficient, the matching `[General]` setting supplies it: [`MyEffectivenessCoefficientDefault`](/keys/myeffectivenesscoefficientdefault/), [`TargetEffectivenessCoefficientDefault`](/keys/targeteffectivenesscoefficientdefault/), [`TargetSpecialThreatCoefficientDefault`](/keys/targetspecialthreatcoefficientdefault/), [`TargetStrengthCoefficientDefault`](/keys/targetstrengthcoefficientdefault/) and [`TargetDistanceCoefficientDefault`](/keys/targetdistancecoefficientdefault/). `SpecialThreatValue` has no such default.

:::caution[A per-type zero does not survive a later layer]
Each later rules layer that contains the type's section, such as the map, reads the coefficients again with the same fallback. A coefficient written as `0` is replaced by the `[General]` default at the first later layer whose copy of the section omits the key. An explicit `0` therefore lasts only until such a layer, unless the matching `[General]` default is also zero.
:::

```ini title="rules.ini"
[General]
TargetEffectivenessCoefficientDefault=1
TargetDistanceCoefficientDefault=-1

[MYTANK] ; example UnitType
MyEffectivenessCoefficient=2
TargetStrengthCoefficient=-0.5
```

`MYTANK` gives double weight to how much it can hurt a candidate, prefers wounded candidates, and takes the two `[General]` defaults for the coefficients it does not set. These are example values, not recommendations.

:::caution[`IsThreatRatingNode` has no effect]
The per-type coefficients are in force for every house from the first frame of every game. [`IsThreatRatingNode=yes`](/keys/isthreatratingnode/) was meant to switch them on when a house owned such a structure, so it changes nothing. The house-wide coefficients it would have replaced are listed under [settings without effect](#settings-without-effect).
:::

### Adjustments after scoring

Before these adjustments, a type with `VHPScan=Normal` changes the score by the candidate's [estimated health](#estimated-health). A candidate whose estimate is below `1` scores half. A candidate whose estimate is at most half its type's [`Strength`](/keys/strength/), rounded down, scores double. Any other candidate keeps its score.

Then these adjustments apply after the score is calculated, in this order:

1. If this house has been ordered to hunt with everything and has a declared enemy, any candidate outside that enemy scores exactly `1`.
2. A scan for power plants adds `Power × 1000` for a building with a positive [`Power`](/keys/power/), and sets any other building's score to zero.
3. A scan for factories sets the score of a building that produces nothing to zero.
4. A scan for base defenses sets the score of any candidate with no primary weapon to zero. A scan for garrisonable structures rejects everything else and adds `1000` for each occupant a structure holds at most; a scan for tech structures keeps only [`NeedsEngineer=yes`](/keys/needsengineer/) structures and adds `1000`.
5. If this object's primary weapon sets [`Supress=yes`](/keys/supress/), the score is halved once for each cell near the candidate that holds a building of this house or an ally. The cells checked are the square rings around the candidate's cell, out to one cell less than the [`FireSupress`](/keys/firesupress/) distance in `[CombatDamage]`. A building that covers several of those cells halves the score several times. At `FireSupress=1` there is no ring to check, so the halving never happens until `FireSupress` is raised.
6. A score of exactly zero rejects the candidate. Any other score below `1` is raised to `1`.

## Estimated health

Each object has an estimated health next to its [strength](/keys/strength/). It starts at the object's strength and returns to its strength when the object is repaired to full. It drops to the strength at once when the strength falls below it. Otherwise it recovers one point on each frame whose frame count has bit 2 set, until it matches the strength. Recovery first lifts a value below `-30` to `-29`, so an estimate can stay negative while more estimated damage is on its way than the object has health.

A shot takes its estimated damage off its target when it is fired. The estimate starts from the weapon's `Damage`, scaled by the firer's house and object firepower biases and its veterancy, as a hit is, but without the bunker, garrison and transport multipliers. The divisor is the target's house country armor multiplier for the firer's type's category, times the firer's own armor multiplier. The target's veteran armor divides the result again, and a result below `1` becomes `1`. The warhead's [`Verses`](/keys/verses/) against the target's armor at zero distance then gives the figure. A sonic or fire-particle weapon estimates nothing.

A shot takes no estimate when it is inaccurate: its projectile sets [`Inaccurate=yes`](/keys/inaccurate/), or its firer is moving and its type does not set [`JumpJet=yes`](/keys/jumpjet/).

A unit that picks a target from a hunt scan, an area-guard scan, or a scan for a nearby target while it moves or harvests takes the same estimate for its chosen weapon, unless that weapon's projectile is `Inaccurate=yes`. The scan takes the estimate only when it picks a new target. A `DistributedFire` object takes none.

## Which weapon the score assumes

The effectiveness terms and every range test in the rejection table use the weapon each side would choose against the other. An object fires its primary slot unless a rule picks the secondary. After the rules for deployed, garrisoned, gattling and other special weapons, these are checked in order, and the first that applies decides:

- An empty slot, or a secondary weapon with [`NeverUse=yes`](/keys/neveruse/), means the primary.
- A primary with an [`IsLocomotor=yes`](/keys/islocomotor/) warhead leaves structures to the secondary.
- A secondary with `AreaFire=yes` is used while the object is on the Unload mission.
- A weapon whose targeting requirements, such as [`CanTarget`](/keys/cantarget/), refuse the target leaves it to the other weapon.
- Against a map cell, an object with [`LandTargeting=2`](/keys/landtargeting/) uses the secondary unless the cell is water. A naval one also uses it against a bridge over water. Any other object uses the primary.
- Against a target with an [active shield](/systems/shields/#targeting) that the primary's warhead has `0%` `Verses` against, the secondary is used.
- When the secondary's warhead has `0%` `Verses` against the target's armor, the primary is used. Otherwise, when the primary's has, the secondary is used.
- Against an object on water or a beach, not in the air and not on a bridge, the object's [`NavalTargeting`](/keys/navaltargeting/) decides.
- Against an object on the ground elsewhere, `LandTargeting=2` picks the secondary.
- Against an object in the air, the secondary is used when its projectile is `AA=yes`.

The Phobos [`ForceWeapon` keys](/systems/forced-weapons/) of the object's type are tested before this list and before the gattling, open-topped, overpowered, `Airstrike` and drain weapon rules, and a weapon they force decides.

The primary slot does not always hold [`Primary`](/keys/primary/). An elite object uses its [`ElitePrimary`](/keys/eliteprimary/) weapon in that slot when it has one, and a building's plugged-in upgrades can replace the weapon in either case; [the elite weapons](/systems/veterancy/#the-elite-weapons) covers both. On this page, "primary weapon" means whatever weapon that slot holds.

### Objects on a bridge

An object on a bridge deck and one on the ground under the same bridge cannot fire at each other, even when ordered to. This holds while both stand in bridge cells and the firer is not in the air.

## Picking the winner

Every scan keeps the candidate with the highest score, and when two tie, the one reached first wins. Every Guard, Area Guard, Patrol, opportunity and building scan is a ring scan.

When aircraft are wanted, a ring scan first makes two passes over flying objects. The first pass takes aircraft, [`JumpJet=yes`](/keys/jumpjet/) infantry and vehicles in the air; the second takes any other infantry or vehicle that is off the ground. A Kirov or Floating Disc in flight is therefore found as a flying target. A ground candidate then replaces the flying one only if it scores higher than the best flying score.

A ring scan can stop early. Once it has found an object, it stops at the end of the ring a quarter of the way out, or at the end of the ring halfway out, so it does not see a higher-scoring object farther away. An object found beyond the halfway ring does not stop the scan.

Until a ring scan finds an object, it also looks for a wall to attack in each cell. Only computer-owned objects attack walls this way. A cell counts as a wall target only when **none of** these is true:

1. the difficulty sets [`DestroyWalls=no`](/keys/destroywalls/);
2. the cell has no overlay, or its overlay type is not [`Wall=yes`](/keys/wall/);
3. the wall is out of range of the weapon chosen against it;
4. this object has no primary weapon, or its primary weapon names no warhead;
5. the primary weapon's projectile sets `AG=no`;
6. the primary weapon's warhead is not `Wall=yes`;
7. the wall has no owner, or belongs to this house or an ally.

Only the third test uses the weapon chosen against the wall. The three after it read the primary slot, even when the secondary would fire, so a secondary weapon built to break walls never makes a wall a target. A nearer wall scores higher. The scan returns the best wall at the end of the ring where it found one, even if an object turns up later in that ring.

The whole-map scan checks aircraft and then every ground object.

## Retaliation

Damage is answered without a scan. The engine tests the rows below in order, and the first row the object matches decides whether it retaliates.

| Condition | Retaliates |
| --- | --- |
| Human-owned and already has a target | No |
| The type is [`CanRetaliate=no`](/keys/canretaliate/) | No |
| A slave, a slave miner, a carrier, a controller that can hold no more, or a computer-owned object that is draining power | No |
| The warhead is [`Veinhole=yes`](/keys/veinhole/) | Yes, unless the object is human-owned and has a movement destination |
| No attacker is known | No |
| The current mission sets [`Retaliate=no`](/keys/retaliate/) | No |
| The attacker is an ally, the parasite inside the object, or disguised so that it looks like a friend or terrain | No |
| The object's weapons average zero damage or less, or it has no primary weapon. A turreted type that is not a gattling is judged by its current turret weapon alone | No |
| The chosen weapon's warhead does not allow retaliation against the attacker's armor: by default a `Verses` figure below `1%`, or [`Versus.<armor>.Retaliate=no`](/systems/armor-types/#switch-forced-fire-retaliation-and-automatic-targeting) | No |
| The chosen weapon may not fire at the attacker, whatever the range: for example the attacker is in the air and the projectile is [`AA=no`](/keys/aa/) | No |
| Human-owned `C4=yes` infantry, or any human-owned object holding the `C4` ability, damaged by a building | No |
| Human-owned vehicle whose [`DeploysInto`](/keys/deploysinto/) type is [`Artillary=yes`](/keys/artillary/) | No |
| Human-owned object other than a building, with [`PlayerReturnFire=no`](/keys/playerreturnfire/) in `[CombatDamage]`, outside Guard, Area Guard and Patrol | No |
| Member of a `Suicide=yes` team | No |
| Computer-owned, and its current target scores higher than the attacker | No |
| Otherwise | Yes |

The computer-owned comparison uses the unrounded threat score, so a fraction can decide it.

An object that retaliates switches to attacking the attacker, whatever its mission. It does so at once when the attacker is in range. Out of range, a computer-owned object still retaliates, but a human-owned one does so only when the attacker is within [`Sight`](/keys/sight/) plus half a cell.

### Closing in on a target

On the attack and area guard missions, an object that has to move looks at its target's place each time its mission runs, and heads for a spot near it. The mission runs again sooner while the target is from 1.1 to 3 cells away and the object is a [`CloseRange=yes`](/keys/closerange/) soldier or its first weapon has a range of 2 cells or less: after half the usual time under an attack order, and after a sixth of it on area guard.

### A damaged building

A damaged building can also take its attacker as a target directly, without the table above. **All of** these must hold:

- the building is not being deconstructed;
- the attacker is not an ally;
- the building has a primary weapon whose projectile is not `AA=yes`;
- the building has no target, or its target is out of range.

The building then targets the attacker, unless the attacker is an aircraft, or the building is human-owned and [`PlayerReturnFire=no`](/keys/playerreturnfire/) is set. In those two cases it turns to a random facing instead.

### Scattering after damage

Only objects that can move scatter.

An object allowed to retaliate still scatters if it ends up with neither a target nor a destination. **Any of** these is enough:

- [`PlayerScatter=yes`](/keys/playerscatter/) in `[CombatDamage]`;
- the object holds the `SCATTER` ability.

Retaliating sets a target at once, so this happens only when an allowed retaliation produced no attack. There are two such cases: a `Veinhole=yes` warhead with no veinhole monster to turn on, and a human-owned object whose attacker is beyond both weapon range and `Sight` plus half a cell.

An object refused retaliation scatters when **all of** these hold:

- its current mission sets [`Scatter=yes`](/keys/scatter/#scope-mission-behavior);
- it is not tethered;
- it is not moving;
- it has neither a target nor a destination;
- it is not an aircraft;
- **any of:** the object is computer-owned; `PlayerScatter=yes` is set; it holds the `SCATTER` ability.

A hit from a [`PreventScatter=yes`](/keys/preventscatter/) warhead causes none of this scattering. An infantryman it hits does not step away from the attacker either.

## Threat ratings that are not target selection

Two settings named for threat play no part in scoring a target.

[`ThreatPosed`](/keys/threatposed/) measures how dangerous an object is, not how attractive it is as a target. It sets the object's value when a team weighs its members, and feeds the per-region threat map each house keeps. It also sizes a computer house's [base defense response](/systems/base-attacked/#the-strength-budget), which multiplies the attacker's value by [`ComputerBaseDefenseResponse`](/keys/computerbasedefenseresponse/) in `[AI]`. Its one effect on targets is that a player's units leave an enemy building with a value of `0` [alone](#why-a-candidate-is-rejected).

[`ThreatAvoidanceCoefficient`](/keys/threatavoidancecoefficient/) is used only for pathfinding, where it scales how much of the threat map a route may cross. A team's [`AvoidThreats=yes`](/keys/avoidthreats/) raises it to `1` for its members.

## Campaign and skirmish differences

- The undiscovered-target rejection applies only in campaigns.
- The `MultiplayPassive` rejection applies only outside campaigns. A [launch file](/formats/spawn-ini/) can lift it, and a neutral house is then scanned like any other. A player's units outside a team still ignore buildings that cannot shoot back or pose no threat, so they attack the armed part of a neutral base and leave the rest.
- An aircraft on Hunt first scans for Tiberium processors only outside campaigns.
- Harvester immunity comes from the multiplayer lobby's harvester truce outside campaigns, and from a scenario's `HarvesterImmune` setting in campaigns.
- Outside campaigns, [`MPLAYER.INI`](/formats/multiplayer-rules/) can rewrite a warhead's `Verses`, which changes every effectiveness term that uses that warhead.

## Settings without effect

Five house-wide coefficients are read and stored but never used, because every house uses the per-type coefficients instead: [`DumbMyEffectivenessCoefficient`](/keys/dumbmyeffectivenesscoefficient/), [`DumbTargetEffectivenessCoefficient`](/keys/dumbtargeteffectivenesscoefficient/), [`DumbTargetSpecialThreatCoefficient`](/keys/dumbtargetspecialthreatcoefficient/), [`DumbTargetStrengthCoefficient`](/keys/dumbtargetstrengthcoefficient/) and [`DumbTargetDistanceCoefficient`](/keys/dumbtargetdistancecoefficient/).

Two target kinds have no effect either. Nothing ever scans for civilians, and a scan that did would reject every candidate. `AG=yes` also adds a boats kind, but no object counts as a boat, so it neither widens nor narrows a scan.

## Berzerk objects

A berzerk object attacks allies as well as enemies, as the ally row of the rejection table describes, but never itself. Its delay between shots is multiplied by [`BerserkROFMultiplier`](/keys/berserkrofmultiplier/), so at the default `0.5` it fires twice as fast. It refuses to fire at a type with [`BerserkFriendly=yes`](/keys/berserkfriendly/). Its owner cannot give it orders other than Stop, which makes it drop its target and guard until it next finds one. In Ares rules, which declare [armor types](/systems/armor-types/), it ignores Stop too. A [`Psychedelic=yes`](/keys/psychedelic/) warhead makes any vehicle, infantryman or aircraft berzerk for a while; a [cyborg hurt below half strength](/keys/berzerkallowed/) and the Go Berzerk trigger action and team mission make infantry berzerk for good.
