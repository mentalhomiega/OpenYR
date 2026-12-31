---
title: Transports
summary: "How transports admit passengers, take them aboard, and let them out, and what happens to passengers when a transport is destroyed."
category: units-movement
keys:
  - Passengers
  - Size
  - SizeLimit
  - IsVehicleTransport
  - PipScale
  - Pip
  - Loadable
  - DeployTime
  - CrewEscape
  - OpenTopped
  - OpenTransportWeapon
  - FireInTransport
  - OpenToppedAnim
  - OpenToppedDamageMultiplier
  - OpenToppedRangeBonus
  - PassengerDeletion.Rate
  - PassengerDeletion.Rate.SizeMultiply
  - PassengerDeletion.UseCostAsRate
  - PassengerDeletion.CostMultiplier
  - PassengerDeletion.CostRateCap
  - PassengerDeletion.AllowedHouses
  - PassengerDeletion.DontScore
  - PassengerDeletion.Soylent
  - PassengerDeletion.SoylentMultiplier
  - PassengerDeletion.SoylentAllowedHouses
  - PassengerDeletion.DisplaySoylent
  - PassengerDeletion.DisplaySoylentToHouses
  - PassengerDeletion.ReportSound
  - PassengerDeletion.Anim
  - PassengerDeletion.UnderEMP
---

A vehicle or aircraft with a [`Passengers`](/keys/passengers/) budget above zero is a transport. A structure or infantry type that sets `Passengers` admits nobody, except a structure with [`InfantryAbsorb=yes`](/keys/infantryabsorb/) or [`UnitAbsorb=yes`](/keys/unitabsorb/), which its owner's infantry or vehicles can enter. A player can order infantry and vehicles aboard a transport, but not aircraft.

```ini title="rules.ini"
[MYAPC]                  ; a UnitType registered in [VehicleTypes]
Passengers=5             ; hold space shared by every passenger aboard
SizeLimit=2              ; the largest Size admitted to that hold
IsVehicleTransport=no    ; refuses vehicles; by default a vehicle boards by Size
PipScale=Passengers      ; draws one pip per unit of space in the hold
```

## Being admitted

When a player points infantry or a vehicle at an allied transport, the result is the first of these that applies:

1. The transport is moving, or it is on a team whose type does not set [`Loadable=yes`](/keys/loadable/). The passenger gets the cannot-enter cursor.
2. The transport is a vehicle that stands on a structure, such as a service depot, or that is being warped out. No enter order is offered.
3. The passenger is a vehicle and the transport sets [`IsVehicleTransport=no`](/keys/isvehicletransport/). No enter order is offered, and the cursor shows what it would over any other allied object.
4. The passenger is under [mind control](/systems/mind-control/#going-into-transports-and-structures), or is a mind controller holding objects and the transport is a vehicle. The passenger gets the cannot-enter cursor.
5. The passenger's type is kept out by [`Passengers.Allowed`](/keys/passengers.allowed/) or [`Passengers.Disallowed`](/keys/passengers.disallowed/). The passenger gets the cannot-enter cursor.
6. The passenger does not fit. Its [`Size`](/keys/size/) must be no larger than the transport's [`SizeLimit`](/keys/sizelimit/), and no larger than the space left in the hold. The space left is `Passengers` minus the `Size` of everyone already aboard, or minus the number aboard, each new passenger taking one place, with [`Passengers.BySize=no`](/keys/passengers.bysize/). A passenger that fails either test gets the cannot-enter cursor.
7. Otherwise, the passenger can board.

A transport with [`NoManualEnter=yes`](/keys/nomanualenter/) offers no enter cursor at all.

A soldier with [`Mechanic=yes`](/keys/mechanic/) or [`OmniHealer=yes`](/keys/omnihealer/), pointed at a damaged transport, offers to repair it. Hold force-move to board the transport instead.

A vehicle with a repair weapon offers to repair a damaged vehicle transport even while force-move is held, so it cannot be ordered aboard one. In a mod that uses Ares, force-move withdraws its offer too.

A computer team loading onto its transport repeats the `IsVehicleTransport`, type-list and size tests, and does not send a member under mind control toward the transport.

Two ways into a hold skip every test above:

- A carryall lifting a vehicle takes it regardless of the transport keys. [`Totable`](/keys/totable/), [`Carryall.Allowed`](/keys/carryall.allowed/) and [`Carryall.SizeLimit`](/keys/carryall.sizelimit/) decide what it can lift.
- A reinforcement group of a [`Full=yes`](/keys/full/) team that includes a transport is created with its passengers already aboard one transport. When the group has an aircraft transport, every member that is not an aircraft transport rides in it, vehicle transports included. Otherwise every member that is not a vehicle transport rides in one vehicle transport. Any other transport of the carrying kind stays outside, empty. The number and sizes of the passengers are not checked against `Passengers` or `SizeLimit`.

## Boarding

An ordered passenger moves onto the cell the transport stands on and is tested again when it arrives. A vehicle repeats the mind-control, `IsVehicleTransport` and size tests. An infantry passenger repeats the ally, mind-control and size tests.

An idle vehicle transport that stands where its passenger cannot walk to drives to the passenger instead. It waits instead while the passenger is walking across a bridge that leads to it, or a cell such as a fence that the passenger can step over but its `MovementZone` does not cover. Both places are judged by the last cell each one arrived on, so the corner of a wall or cliff that a soldier crosses on a diagonal step does not count. A transport that is shut down, for want of its [`Operator`](/keys/operator/) for example, stays where it is.

Several passengers can be sent to a transport that has room for only one of them. Only those that still fit when they arrive get in.

A passenger that passes is taken off the map into the hold. A [gattling weapon](/systems/gattling-weapons/) goes back to its first stage as its vehicle goes in. An infantry passenger that is refused steps aside and stands guard.

## Unloading

A vehicle transport unloads when it deploys, and an aircraft transport lands before it unloads. The [`Passengers`](/keys/passengers/) page gives when a vehicle can deploy and which bridge positions block it.

A vehicle transport first turns its rear toward an open neighboring cell, usually one near its current rear. It does not always pick the nearest open cell. The cell directly ahead is never picked, the cell to the south only when it is almost directly behind, and some other cells only from some facings. If no open cell can be picked, the transport does not unload.

An open cell is one that infantry could walk into, with room for another soldier and no structure, vehicle, other fixed obstacle or enemy in it.

A vehicle transport standing on water it cannot unload onto first drives to a nearby land cell. Passengers then leave one at a time, or all in one frame with [`NoQueueUpToUnload=yes`](/keys/noqueueuptounload/). Each passenger tries the eight sides of the transport in turn, starting behind it, and takes the first side where it could drive or walk into both the neighboring cell and the cell beyond that one. It gets out on the neighboring cell and then moves on to the one beyond. If no side has two such cells, the passenger takes the first side where only the neighboring cell is open, leaving out the side behind the transport, and stays there. A side whose neighboring cell is under a bridge is skipped.

Infantry take one of the spots that let several soldiers share a cell. A vehicle is placed at the center of the neighboring cell, or of the nearest clear cell inside the playable area when the neighboring cell lies outside it or is not clear.

If the transport is on a team, a passenger that gets out joins that team. A transport that leaves its team while it is unloading, for example because an EMP stuns it, still lets the rest out.

If a passenger finds no cell, it goes back aboard, and the transport tries again each time its unload mission runs, until everyone is out or it gets another order.

## Firing from an open-topped transport

The passengers of an [`OpenTopped=yes`](/keys/opentopped/) vehicle fight from inside it. Each passenger stays at the transport's position, picks its own targets within reach of it, and fires its own weapons. A passenger aboard never moves off to chase a target and takes no movement orders.

- A passenger fires only a weapon with [`FireInTransport=yes`](/keys/fireintransport/), and none while the transport is itself off the map, such as inside another transport, or while the transport is being warped out by a chronosphere or a temporal beam.
- A passenger with both a primary and a secondary weapon fires the weapon its type's [`OpenTransportWeapon`](/keys/opentransportweapon/) names, if any, instead of choosing between them. So does a [`DeployFire=yes`](/keys/deployfire/) soldier that has not deployed.
- Each shot's damage is multiplied by [`OpenToppedDamageMultiplier`](/keys/opentoppeddamagemultiplier/), after the passenger's own firepower bonuses, and rounded down. A transport's [`OpenTopped.DamageMultiplier`](/keys/opentopped.damagemultiplier/) replaces the global value, and a passenger's [`OpenTransport.DamageMultiplier`](/keys/opentransport.damagemultiplier/) multiplies the result too.
- The passenger can fire at targets [`OpenToppedRangeBonus`](/keys/opentoppedrangebonus/#scope-global-rules) whole cells beyond its weapon's `Range`, except with arcing projectiles. A transport's [`OpenTopped.RangeBonus`](/keys/opentopped.rangebonus/) replaces the global value, and a passenger's [`OpenTransport.RangeBonus`](/keys/opentransport.rangebonus/) is added to it.
- A weapon with no [`Anim`](/keys/anim/) plays its [`OpenToppedAnim`](/keys/opentoppedanim/) when fired from the transport.

```ini title="rulesmd.ini"
[MYFORTRESS] ; example VehicleType
Passengers=5
OpenTopped=yes

[CombatDamage]
OpenToppedDamageMultiplier=1.3 ; passengers deal 30% more damage from inside
```

Ordering the transport to attack gives every passenger aboard the same target, and ordering it to stop clears their targets. When the transport leaves the map, its passengers lose their targets. The transport's own weapons reach no farther than the shortest primary weapon among its passengers, so an attacking transport closes in until its passengers can fire, unless [`OpenTopped.IgnoreRangefinding`](/keys/opentopped.ignorerangefinding/) is set.

A passenger that gets out behaves as any other object again. A [gunner vehicle](/systems/gunner-vehicles/) works differently: it fires a weapon its first passenger chooses, and the passenger does not fire.

As in Yuri's Revenge, each passenger has its own firing position on the transport, from the art's `AlternateFLH0` to `AlternateFLH4` keys. Seat 1 is the passenger that boarded last and uses `AlternateFLH0`; seat 5 uses `AlternateFLH4`. A seat without its own key uses the transport's [`PrimaryFireFLH`](/keys/primaryfireflh/). A passenger in seat 6 or later has no seat offset and fires from the transport's position, moved only by its [`TurretOffset`](/keys/turretoffset/).

## Losing the transport

When a vehicle transport is destroyed, each passenger gets out onto the transport's cell if it could enter that cell. Passengers that cannot are killed with it, so a transport destroyed over water kills every passenger that cannot enter water. A passenger that gets out of a computer player's vehicle hunts, or joins the vehicle's team when it has one.

Every passenger is killed, and none gets out, when the destroying damage was forced, when the vehicle was falling (for example when a bridge collapsed under it), when it stood more than 208 leptons above the ground, or when its type sets [`Crashable=yes`](/keys/crashable/). Forced damage ignores armor and [`Immune=yes`](/keys/immune/). The passengers of a vehicle that carries an [`Abductor=yes`](/keys/abductor/) weapon get out in all of these cases, where they find room. A [passenger survival chance](/keys/survivor.rookiepassengerchance/) can also kill passengers that would otherwise get out. [Destruction and debris](/systems/destruction-and-debris/#a-vehicle) gives the full order of what a destroyed vehicle does.

An aircraft transport's passengers always die with it, whether it falls or is removed where it stands.

A transport that is `Explodes=yes`, holds the explodes ability, or dies while its current weapon is `Suicide=yes` kills every passenger before it [explodes](/systems/destruction-and-debris/), so none gets out. [`Explodes.KillPassengers=no`](/keys/explodes.killpassengers/#scope-aircrafttype) lets them out as from any other destroyed transport.

A passenger killed with a vehicle transport, or with an aircraft transport shot down in the air, counts as a kill for the attacker and can earn it [experience](/systems/veterancy/#earning-experience). A passenger of a `Crashable=yes` vehicle that was not above 208 leptons, or of an aircraft removed on the ground, is killed with no attacker credited.

A vehicle whose artwork sets [`DeathFrames`](/keys/deathframes/) becomes a wreck when it is destroyed. It settles its passengers at that moment, as an outright death does, unless its type sets [`WreckReleasesPassengers=no`](/keys/wreckreleasespassengers/#scope-unittype). With that setting, passengers still aboard when the wreck explodes die with it.

Any vehicle with `Passengers` above zero produces no escaping crew when it is destroyed, whether or not it carries anyone. [`CrewEscape`](/keys/crewescape/) covers that exclusion. A transport taken by a vehicle thief still [releases the thief](/systems/capture/#stealing-a-vehicle).

## Erasing passengers

A transport whose type sets the Phobos key [`PassengerDeletion.Rate`](/keys/passengerdeletion.rate/) above 0, or [`PassengerDeletion.UseCostAsRate=yes`](/keys/passengerdeletion.usecostasrate/), erases its passengers one at a time. Any object type with passengers can do this, including a structure that infantry or vehicles enter.

```ini title="rulesmd.ini"
[MYGRINDER]                         ; example VehicleType
Passengers=3
PassengerDeletion.Rate=150          ; frames for each passenger of Size 1
PassengerDeletion.Soylent=yes       ; pays for enemy passengers
```

1. The transport picks the passenger that entered first among those [`PassengerDeletion.AllowedHouses`](/keys/passengerdeletion.allowedhouses/) allows, and starts a countdown for it: `PassengerDeletion.Rate` frames, times its `Size` with [`PassengerDeletion.Rate.SizeMultiply`](/keys/passengerdeletion.rate.sizemultiply/). With `PassengerDeletion.UseCostAsRate` the countdown is instead its `Cost` in frames, scaled by [`PassengerDeletion.CostMultiplier`](/keys/passengerdeletion.costmultiplier/) and limited by [`PassengerDeletion.CostRateCap`](/keys/passengerdeletion.costratecap/).
2. When the countdown runs out, the passenger that entered first among the allowed ones is erased, which is a different passenger when that one has left. The transport hands the gunner's place on as an unload does.
3. The countdown starts again for the next allowed passenger. It stops while no passenger is allowed, and waits while the transport is out of the map, or while it is deactivated or disabled by an EMP unless [`PassengerDeletion.UnderEMP=yes`](/keys/passengerdeletion.underemp/).

An erased passenger dies with its own passengers, plays [`PassengerDeletion.ReportSound`](/keys/passengerdeletion.reportsound/) and one [`PassengerDeletion.Anim`](/keys/passengerdeletion.anim/) at the transport, and counts as killed by the transport unless [`PassengerDeletion.DontScore=yes`](/keys/passengerdeletion.dontscore/). A parasite inside it gets out first. [`PassengerDeletion.Soylent=yes`](/keys/passengerdeletion.soylent/) pays the transport's owner for it.

With [`PassengerDeletion.DisplaySoylent=yes`](/keys/passengerdeletion.displaysoylent/) the amount shows at the transport's center in its owner's color; the Phobos key `PassengerDeletion.DisplaySoylentOffset` is not read.

## Showing the hold

A transport's pip row shows the hold: one pip for each unit of space. A passenger fills as many pips as its `Size`, so a `Size=3` passenger shows three. A soldier's first pip takes the color its [`Pip`](/keys/pip/) sets, a vehicle's first pip is blue, and the further pips of either are white.

[`PipScale`](/keys/pipscale/) and [`MaxPips`](/keys/maxpips/) set how many pips the row has. When the hold has more space than the row has pips, the passengers beyond the last pip are not drawn.
