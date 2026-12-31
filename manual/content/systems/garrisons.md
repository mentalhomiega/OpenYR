---
title: Garrisons
summary: "How soldiers move into a structure, fire from inside it, change its owner, and come back out."
category: buildings-economy
keys:
  - OccupantAnim
  - CanBeOccupied
  - MaxNumberOccupants
  - CanOccupyFire
  - ShowOccupantPips
  - MuzzleFlash0
  - Occupier
  - Assaulter
  - AssaultAnim
  - OccupyWeapon
  - EliteOccupyWeapon
  - OccupyPip
  - OccupyDamageMultiplier
  - OccupyROFMultiplier
  - OccupyWeaponRange
  - UC.PassThrough
  - UC.FatalRate
  - UC.DamageMultiplier
  - SubjectToTrenches
---

A structure with [`CanBeOccupied=yes`](/keys/canbeoccupied/) holds up to [`MaxNumberOccupants`](/keys/maxnumberoccupants/) soldiers whose type sets [`Occupier=yes`](/keys/occupier/). With [`CanOccupyFire=yes`](/keys/canoccupyfire/), the structure fires its occupants' weapons for as long as one of them is inside.

```ini title="rulesmd.ini"
[MYOFFICES]             ; a BuildingType registered in [BuildingTypes]
CanBeOccupied=yes
MaxNumberOccupants=6
CanOccupyFire=yes

[MYRIFLEMAN]            ; an InfantryType registered in [InfantryTypes]
Occupier=yes
OccupyWeapon=MyGarrisonGun
EliteOccupyWeapon=MyEliteGarrisonGun
OccupyPip=PersonBlue
```

## Moving in

A structure can take a soldier with `Occupier=yes` when all of these hold. A soldier with `Assaulter=yes` and no `Occupier=yes` enters a structure under [Clearing](#clearing) instead.

- the soldier's type sets `Occupier=yes`;
- the soldier is not under [mind control](/systems/mind-control/#going-into-transports-and-structures);
- fewer than `MaxNumberOccupants` soldiers are inside;
- the structure is above the [`ConditionRed`](/keys/conditionred/) health ratio, or, in Ares rules, which declare [armor types](/systems/armor-types/), its `TechLevel` is not `-1`;
- the structure is not being built up, sold or warped out;
- the structure belongs to the soldier's house, or to a house whose country sets [`MultiplayPassive=yes`](/keys/multiplaypassive/).

A player who points such a soldier at a structure that can take it gets the enter cursor, unless the force-attack key (Left Ctrl by default) is held; then the cursor is the attack cursor. The soldier walks to the structure and goes inside when it reaches the structure. If the structure can no longer take it by then, the soldier steps aside. If the structure stops being able to take it while the soldier is still on the way, the soldier stops where it is.

An occupant is off the map while it is inside. It cannot be selected, attacked or healed.

## Clearing

A soldier with `Assaulter=yes` and no `Occupier=yes` enters a structure when all of these hold:

- the structure has at least one occupant;
- the structure's house is not allied with the soldier's house, and the same house counts as allied;
- the structure is not being built up, sold or warped out.

Free room, red health and a passive house do not matter here. The soldier then kills every occupant at once and gets their kills. Each death plays the soldier's primary weapon's [`AssaultAnim`](/keys/assaultanim/#scope-weapontype) at that occupant's muzzle point. The soldier does not stay inside; it steps aside and remains on the map.

## Owner

A garrisonable structure with `TechLevel=-1`, such as a civilian building, belongs to the first house whose country is on the `Civilian` side while it is empty. When the first soldier moves in, the structure passes to that soldier's house; when the last one leaves, it passes back. The change of owner scores nothing and springs no triggers.

The player hears [`BuildingGarrisonedSound`](/keys/buildinggarrisonedsound/) at the first soldier of theirs to move in, and [`BuildingAbandonedSound`](/keys/buildingabandonedsound/) when their garrison empties. With [EVAMD.INI](/formats/eva-ini/), the announcer adds `EVA_StructureGarrisoned` and `EVA_StructureAbandoned`. Units already heading for the structure keep it as their goal.

A structure that can be built, such as the Battle Bunker, keeps its owner whether or not anyone is inside, and so does every structure when no house is on the `Civilian` side.

## Appearance

A structure with occupants draws frame 2 of its art instead of the frame for its animation stage. Damage adds 1 to the frame, so an occupied, damaged structure draws frame 3, or frame 1 when its `TechLevel` is `-1`. A structure is damaged at [`ConditionRed`](/keys/conditionred/) health, or at [`ConditionYellow`](/keys/conditionyellow/) health when its `TechLevel` is above 0.

While it has occupants and its health is above `ConditionYellow`, the idle and active animations run their [garrisoned names](/keys/idleanimgarrisoned/). A damaged structure runs the damaged names instead.

## Firing

A `CanOccupyFire=yes` structure with at least one occupant searches for targets and fires like a defense. Its owner can also order it to attack a target within range.

Occupants take turns firing, in the order they moved in. Each shot uses the current occupant's [`OccupyWeapon`](/keys/occupyweapon/), or its [`EliteOccupyWeapon`](/keys/eliteoccupyweapon/) when that soldier is elite. An occupant whose type leaves that weapon unset fires its own primary weapon instead. The weapon's [`Range`](/keys/range/#scope-weapontype) does not limit how far the shot reaches; `OccupyWeaponRange` below does.

When an occupant is killed inside, the turn stays with the soldier that had it. If that was the dead one, the next in the order takes the turn, and the first one after the last.

Three `[CombatDamage]` settings change a garrison's fire:

- [`OccupyDamageMultiplier`](/keys/occupydamagemultiplier/) multiplies the damage of every shot.
- The delay between shots is the weapon's delay divided by the number of occupants, then divided by [`OccupyROFMultiplier`](/keys/occupyrofmultiplier/). More occupants fire faster.
- [`OccupyWeaponRange`](/keys/occupyweaponrange/) sets, with the size of the foundation, how far the structure fires.

Shots leave from the art entry's [`MuzzleFlash0`](/keys/muzzleflash0/) through `MuzzleFlash9`, one point per occupant. The weapon's [`OccupantAnim`](/keys/occupantanim/#scope-weapontype) plays at that point for each shot, drawn in front of the structure. A weapon without an `OccupantAnim` shows no animation for these shots, even when it has a regular `Anim`.

## Shots that reach the occupants

A structure with a [`UC.PassThrough`](/keys/uc.passthrough/) above `0%` and at least one occupant lets that share of the shots at it hit an occupant instead. This applies to shots that damage the structure and are not forced. A passed shot does no damage to the structure; an empty structure takes every shot. A projectile with [`SubjectToTrenches=no`](/keys/subjecttotrenches/) passes all of its shots through.

A passed shot picks one occupant at random. At the [`UC.FatalRate`](/keys/uc.fatalrate/) share it destroys that occupant outright. Otherwise the occupant takes the shot's damage times [`UC.DamageMultiplier`](/keys/uc.damagemultiplier/) through its own damage rules, so the warhead's `Verses` against the occupant's armor still applies. An occupant that dies leaves the garrison and counts as a kill for the attacker.

A blast that reaches several cells of a large structure rolls once for each cell, as [Which candidates are damaged](/systems/warheads/#which-candidates-are-damaged) describes.

## Pips

A garrisonable structure under the mouse, or selected, shows a row of figures with one figure per `MaxNumberOccupants` slot, when the player sees its pips. The player sees them on a structure of an ally or of a house it spies on, and on a structure of a house whose country sets `MultiplayPassive=yes`, such as an empty civilian structure. A structure of an active enemy house shows no row, even when it can hold soldiers. A slot with a soldier inside shows that soldier's [`OccupyPip`](/keys/occupypip/) figure; an empty slot shows an empty figure. [`ShowOccupantPips=no`](/keys/showoccupantpips/) hides the row.

## Moving out

The owner empties a garrison with the Deploy command while the structure is selected, or by clicking the structure while it is the only object selected.

Occupants also leave when the structure is destroyed. In a `TechLevel=-1` structure they also leave when it falls to the `ConditionRed` health ratio or below. While it stays at that ratio, its firing turn goes back to the first occupant on every frame, even when the structure is empty.

Each occupant leaving is placed on the nearest cell next to the structure that it could walk into, and stands guard there. An occupant with no such cell is removed from the game.

Selling a structure lets its occupants out the same way. An occupant with no such cell is placed on the structure's center instead, and is removed only if it cannot be placed there either.
