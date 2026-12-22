---
title: Production and factories
summary: "How houses order, build, pay for and release objects, and which rules limit what they can build."
category: buildings-economy
keys:
  - Armory
  - BuildLimit
  - BuildSpeed
  - BuildTime
  - BuildupTime
  - ConstructionYard
  - CanBeReversed
  - Cost
  - DoubleOwned
  - Factory
  - FreeUnit
  - GameSpeedBias
  - Gate
  - GateStages
  - Hospital
  - LowPowerPenaltyModifier
  - MaximumQueuedObjects
  - MaxLowPowerProductionSpeed
  - MinLowPowerProductionSpeed
  - MultipleFactory
  - MultipleFactoryCap
  - Owner
  - PadAircraft
  - PlacementDelay
  - Prerequisite
  - PrerequisiteBarracks
  - Cloning
  - PrerequisiteFactory
  - PrerequisiteGDIFactory
  - PrerequisiteNodFactory
  - PrerequisitePower
  - PrerequisiteProc
  - PrerequisiteProcAlternate
  - PrerequisiteRadar
  - PrerequisiteTech
  - ReverseEngineersVictims
  - ReversedAs
  - ScoldSound
  - SecretBuilding
  - SecretBuildings
  - SecretInfantry
  - SecretLab
  - SecretUnit
  - SecretUnits
  - SeparateAircraft
  - TechLevel
  - Wall
  - WallBuildSpeedCoefficient
  - WeaponsFactory
related:
  - type: system
    id: ai-base-building
  - type: system
    id: power
---

Players and computer houses produce objects in two different ways.

A player's house has six production slots: one each for infantry, vehicles, ships, aircraft, structures and defenses. A ship is a `Naval=yes` vehicle type, and it has a slot of its own, so a ship and a vehicle can be built at once. A defense is a structure whose [`BuildCat=`](/keys/buildcat/) is `Combat`, and it has a slot of its own too, so a defense and another structure can be built at once. Each slot builds one object at a time, with a queue behind it, however many factories the house owns. Six war factories do not build six vehicles at once. They only change how long the one vehicle in the slot takes, as [More than one factory](#more-than-one-factory) explains.

A computer house has no production slots. Each of its factory structures builds an object of its own, so six war factories build six vehicles at a time. Every idle factory takes the type its house currently wants for that category, so factories that start together build the same type. The house chooses again each time an object of that category leaves a factory.

In both cases an object takes 54 production steps, and part of its price is charged as the steps advance. The finished object then waits out of play until a factory lets it out.

## What counts as a factory

A BuildingType is a factory when its [`Factory=`](/keys/factory/) names the kind of object it produces.

```ini title="rules.ini"
[MYWEAP] ; example war factory BuildingType
Factory=UnitType
WeaponsFactory=yes
Owner=GDI,Nod
```

When a player orders an object, the house looks for a structure that passes all of these tests, in this order:

- it is on the map;
- it is owned by this house;
- its [`Factory=`](/keys/factory/) names the kind of object being ordered;
- it is switched on;
- it is neither being sold nor queued to be sold;
- the product has not reached its [build limit](#build-limits);
- the factory type's [`Owner=`](/keys/owner/) shares at least one country with the product's `Owner=`.

The country a structure acts for plays no part in this test. A captured construction yard therefore builds the structures whose `Owner=` shares a country with its own type's `Owner=`, and its prerequisites still apply.

The search takes the first [primary factory](#the-primary-factory) it finds that passes. Without one, it takes the last passing structure. For an aircraft, a pad already in radio contact with an aircraft, such as one parked on it, is used only when no free pad passes.

A computer house does not search. Each of its factories builds whatever the house has chosen next for its category.

:::caution[Use the long names in Factory=]
Write `UnitType`, `InfantryType`, `AircraftType` or `BuildingType`. `Factory=` also accepts the short names `Unit`, `Infantry`, `Aircraft` and `Building`, but a player's factory search never matches them, so such a structure never produces for a player. It still counts toward the [multiple-factory adjustment](#more-than-one-factory) for its category. A computer house's factories accept the short names and produce normally.

Names are matched without regard to case. A name the engine does not recognize leaves the type a non-factory.
:::

### The primary factory

A player's finished objects leave from the primary factory of their kind whenever it passes the factory search.

Toggling the flag on a structure clears it from every other structure of the house on the map whose `Factory=` names the same kind and whose `Naval=` setting matches, then sets it on the chosen one. A naval yard and a vehicle factory therefore keep separate primaries. Toggling the current primary clears its flag and leaves the house with no primary. EVA announces a newly set primary to a player-controlled house.

A structure that changes hands by capture or mind control loses its flag, and its new owner flags it only if that owner has no primary of its kind. Selling or losing the primary flags no other structure: the house has no primary of that kind until a factory of the kind is placed or toggled. An [`IsMobileWar=yes`](/keys/ismobilewar/) structure takes the flag when it first opens, unless it already has it.

The cursor that offers the toggle appears only over a structure that passes all of these, in this order:

- it is not stunned by an [EM pulse](/systems/emp-pulse/);
- its `Factory=` names a kind of object;
- it belongs to the local player;
- its house owns more than one factory of that kind;
- for an infantry factory, another structure of the house has `Factory=InfantryType`.

The last test checks only the long name. A second barracks written `Factory=Infantry` counts toward the test above it but not toward this one, so the cursor is not offered.

:::caution[Placing a factory can flag it primary]
A newly placed factory is flagged primary only when its house has no primary of its kind. A factory placed while its kind already has a primary is not flagged. Use the toggle above to move the primary to another factory of the same kind.
:::

## What a house may build

Five gates decide whether a house may build an object type, and a type must pass all five unless the house has [reverse engineered](#reverse-engineering) it, owns a [tech secret lab](#tech-secret-labs) that offers it, or owns a structure on the type's [`PrerequisiteOverride=`](/keys/prerequisiteoverride/) list. Each of those leaves only the [build limit](#build-limits) to check.

By default ([`RecheckPrerequisites=yes`](/keys/recheckprerequisites/)), [the sidebar sweep](/systems/sidebar/#what-removes-a-cameo) applies all five gates again and cancels production of any type that fails.

### Tech level

[`TechLevel=-1`](/keys/techlevel/#scope-aircrafttype) makes a type unbuildable, unless the house owns a structure on its [`PrerequisiteOverride=`](/keys/prerequisiteoverride/) list. Otherwise the type's level must not exceed the house's tech level. A house's level comes from [its section in the map](/keys/techlevel/#scope-house-per-scenario) and defaults to the scenario number. Outside campaigns, every house the session sets up gets the session's chosen level instead, which starts from [`[MultiplayerDefaults] TechLevel`](/keys/techlevel/#scope-global-rules).

### Country and stolen technology

[`RequiredHouses=`](/keys/requiredhouses/) limits a type to the countries it lists, and [`ForbiddenHouses=`](/keys/forbiddenhouses/) excludes the countries it lists. The test uses the house's own country: the one its house record names with [`Country=`](/keys/country/), or, when the record names none, the country its own name gives. An [`ActsLike=`](/keys/actslike/) setting does not change it.

A type with [`RequiresStolenAlliedTech=yes`](/keys/requiresstolenalliedtech/), [`RequiresStolenSovietTech=yes`](/keys/requiresstolensoviettech/) or [`RequiresStolenThirdTech=yes`](/keys/requiresstolenthirdtech/) needs the house to have stolen the first, second or third side's technology. A spy steals it by [infiltrating a `BuildTech` structure](/systems/capture/#infiltrating-it).

### Prerequisites

Every entry in the type's [`Prerequisite=`](/keys/prerequisite/) list must be satisfied. An entry naming a BuildingType requires the house to own at least one live structure of exactly that type. A structure counts from the moment it is placed, so the prerequisite unlocks during its buildup animation. It still counts while switched off.

Eight group names are satisfied by owning any structure on the matching rules list:

| `Prerequisite=` entry | List read |
| --- | --- |
| `POWER` | [`PrerequisitePower`](/keys/prerequisitepower/) |
| `FACTORY` | [`PrerequisiteFactory`](/keys/prerequisitefactory/) |
| `BARRACKS` | [`PrerequisiteBarracks`](/keys/prerequisitebarracks/) |
| `RADAR` | [`PrerequisiteRadar`](/keys/prerequisiteradar/) |
| `TECH` | [`PrerequisiteTech`](/keys/prerequisitetech/) |
| `GDIFACTORY` | [`PrerequisiteGDIFactory`](/keys/prerequisitegdifactory/) |
| `NODFACTORY` | [`PrerequisiteNodFactory`](/keys/prerequisitenodfactory/) |
| `PROC` | [`PrerequisiteProc`](/keys/prerequisiteproc/), or a unit on [`PrerequisiteProcAlternate`](/keys/prerequisiteprocalternate/) |

A house that owns a structure on the type's [`PrerequisiteOverride=`](/keys/prerequisiteoverride/) list skips the entries above.

:::caution[An upgrade prerequisite checks only the newest structure]
When a prerequisite names an upgrade (a type with [`PowersUpBuilding=`](/keys/powersupbuilding/)), one structure decides the test: the house's newest structure that is on the map, switched on and not being sold, whatever its type. The prerequisite is met only if that structure has the upgrade installed. The same upgrade installed on any other structure does not count.
:::

### Ownership

This gate applies only to structures. A BuildingType passes when its `Owner=` list is not empty. Whether a construction yard can build it is then decided by the factory search, which requires the factory's `Owner=` to share a country with the product's, for every kind of object, except for a [reverse engineered](#reverse-engineering) type. [`DoubleOwned=yes`](/keys/doubleowned/) opens the type to every country, but only outside campaign games.

### Build-limit gate

The last gate is the [build limit](#build-limits). It is the only gate the factory search applies again when an order is placed.

### Reverse engineering

A house that has reverse engineered an infantry, vehicle or aircraft type skips the tech-level, country and stolen-technology, and prerequisite gates for it. [`TechLevel=-1`](/keys/techlevel/#scope-aircrafttype) does not block it. The [build limit](#build-limits) still applies, and structures cannot be reverse engineered.

A house reverse engineers a type when a structure with [`Grinding=yes`](/keys/grinding/) and [`ReverseEngineersVictims=yes`](/keys/reverseengineersvictims/) grinds up an infantryman or vehicle. It learns the victim's type, or the type the victim names with [`ReversedAs`](/keys/reversedas/), whichever side the type belongs to. A victim with [`CanBeReversed=no`](/keys/canbereversed/) teaches nothing. A saved game keeps what the house has learned.

Any factory of the matching kind that the house owns can then build the type, whatever side the factory's [`Owner=`](/keys/owner/) names. The factory must still be on the map, switched on and not being sold. A naval vehicle still needs a naval factory.

When the player's house learns a new type, the announcer says `EVA_ReverseEngineeredInfantry` or `EVA_ReverseEngineeredVehicle`, then `EVA_NewTechnologyAcquired`.

```ini title="rulesmd.ini"
[MYGRINDER]                 ; example BuildingType
Grinding=yes                ; takes in the owner's infantry and vehicles
ReverseEngineersVictims=yes ; and teaches the owner their types

[ENGINEER]                  ; example InfantryType
CanBeReversed=no            ; grinding an engineer teaches nothing
```

### Computer houses

A computer house faces only the tech-level gate and the country and stolen-technology gate, and an owned [`PrerequisiteOverride=`](/keys/prerequisiteoverride/) structure lifts both for it. Every type that passes them counts as buildable, and [base planning](/systems/ai-base-building/) decides what the house actually produces.

## Tech secret labs

A BuildingType with [`SecretLab=yes`](/keys/secretlab/) is a tech secret lab. While a lab is on the map under a house's control, the house may build the lab's item without meeting the item's tech level, country, stolen-technology or prerequisite gates. [`TechLevel=-1`](/keys/techlevel/#scope-aircrafttype) does not block the item. The [build limit](#build-limits) and [the factory search](#what-counts-as-a-factory) still apply, so the house also needs a factory that passes the search for the item.

A lab offers its item whether or not it has power, and the offer ends when the lab is taken off the map. Capturing a lab moves the item to the new owner, and the previous owner loses it. Losing a lab is handled as the sidebar handles a lost prerequisite: the item's cameo is removed at the next check, as [what removes a cameo](/systems/sidebar/#what-removes-a-cameo) describes, unless [`RecheckPrerequisites=no`](/keys/recheckprerequisites/) keeps it.

### What a lab offers

A lab offers the first of these that is set:

1. the infantry type named by [`SecretInfantry=`](/keys/secretinfantry/#scope-buildingtype) on the lab's type;
2. the vehicle type named by [`SecretUnit=`](/keys/secretunit/) on the lab's type;
3. the structure type named by [`SecretBuilding=`](/keys/secretbuilding/) on the lab's type;
4. the item the lab drew when the game started.

A type that sets more than one of the three keys offers only the first. The keys apply in campaign missions too. A lab with none of the three keys that drew nothing offers nothing.

```ini title="rulesmd.ini"
[CASLAB]               ; example BuildingType
SecretLab=yes
SecretUnit=DTRUCK      ; this lab always offers the demolition truck
```

### The draw

When a skirmish or network game starts, each lab on the map draws its item at random from the entries of [`SecretInfantry`](/keys/secretinfantry/#scope-global-rules), [`SecretUnits`](/keys/secretunits/) and [`SecretBuildings`](/keys/secretbuildings/) in `[General]`, taken as one list in that order. The labs draw in the order they were created.

A drawn entry stays in the list, so two labs can draw the same item. Each lab draws from the list with one more entry cut from its end than the lab before it: the first lab can draw any entry, the second cannot draw the last one, and so on. A map with more labs than the list has entries draws for none of them.

A campaign mission draws nothing, and neither does a lab that appears after the game has started. Such a lab offers an item only through the three keys. A lab keeps its drawn item when it changes hands, and a saved game keeps it.

### The draw under Ares rules

When the rules declare [`[ArmorTypes]`](/systems/armor-types/), a lab draws its item when a country that is not [`MultiplayPassive=yes`](/keys/multiplaypassive/) gets it, in place of the draw above: when that country owns the lab as a skirmish or network game starts, builds it, captures it or is given it. A lab that a passive country such as Neutral owns offers nothing until a playing country takes it. The lab keeps its item through later changes of hands, unless its type sets [`SecretLab.GenerateOnCapture=yes`](/keys/secretlab.generateoncapture/), which draws again for each playing country that takes it. A draw that finds no item leaves the lab empty, and the next playing country to take the lab draws again.

Each draw picks uniformly from the lab type's [`SecretLab.PossibleBoons`](/keys/secretlab.possibleboons/), or, when the type has none, from the `[General]` lists above. It leaves out every item the new owner can already build and every item whose [`SecretLab.RequiredHouses`](/keys/secretlab.requiredhouses/) or [`SecretLab.ForbiddenHouses`](/keys/secretlab.forbiddenhouses/) refuses the owner's country. Labs draw independently of each other, so several labs can offer the same item and any number of labs can draw. A campaign mission draws only when a lab is built or changes hands during play.

## Build limits

The sign of [`BuildLimit=`](/keys/buildlimit/) chooses what the limit counts.

| `BuildLimit=` | Counted | Effect |
| --- | --- | --- |
| Above zero | Objects of the type the house owns now, including one still in production | Losing one frees room for another |
| Zero | Nothing | The type can never be built |
| Below zero | Objects of the type the house has ever produced | Losing one frees nothing |

A positive limit can count more than the objects of the type itself:

- In Ares rules, which declare armor types of their own in `[ArmorTypes]`, a UnitType with a [`DeploysInto=`](/keys/deploysinto/) structure also counts the house's structures of that type, so construction yards use up an MCV's limit. A BuildingType also counts the vehicles it [undeploys into](/keys/undeploysinto/). Yuri's Revenge rules count the type alone.
- An InfantryType with [`VehicleThief=yes`](/keys/vehiclethief/) also counts the house's vehicles that infantry of its type has entered.

A positive limit counts an object from the moment its production starts. A type the house is already building still counts as buildable, so the build is not canceled when its unfinished object brings the count to the limit.

On the sidebar, a type that has reached a positive limit is drawn darkened. A type whose zero or negative limit is used up loses its cameo.

A player's orders are checked against the limit in two places:

1. The factory search rejects every structure while the product is at its limit, so a new order fails.
2. An order that would join a [queue](#the-queue) is refused when the objects owned or produced, plus the object under construction and everything already queued, reach the limit. At a positive limit, the object under construction is already among the objects owned, so the check counts it only once. With `BuildLimit=2`, nothing finished and one in production, one more order joins the queue and the next is refused. It has no case for structures, which are never queued.

:::caution[Build limits do not restrain a computer house]
A computer house's factories never check the limit, so the computer keeps producing a type past it. The limit still applies on a few other computer paths. The most visible is team creation. Outside campaigns, a computer team that names a member at its build limit cannot be created. In a campaign it can still form if the house already owns a recruitable member of that type.
:::

## How long it takes

Build time is counted in game frames. It is computed in this order and truncated to a whole number after each step:

1. Start from the object's [`Cost=`](/keys/cost/#scope-aircrafttype), multiplied by [`BuildSpeed`](/keys/buildspeed/) and by 0.9 frames per credit. A structure uses its `Cost=` as written, which includes the price of any [`FreeUnit`](/keys/freeunit/) or pad aircraft that comes with it. (Repair costs use the price without them.) A type's [`BuildTime.Cost`](/keys/buildtime.cost/) replaces `Cost=` here, and its [`BuildTime.Speed`](/keys/buildtime.speed/) replaces `BuildSpeed`.
2. Multiply by the owner country's build-time multiplier for the object's kind: [`BuildTimeInfantryMult`](/keys/buildtimeinfantrymult/), [`BuildTimeUnitsMult`](/keys/buildtimeunitsmult/), [`BuildTimeAircraftMult`](/keys/buildtimeaircraftmult/), [`BuildTimeBuildingsMult`](/keys/buildtimebuildingsmult/) or [`BuildTimeDefensesMult`](/keys/buildtimedefensesmult/).
3. Multiply by the type's [`BuildTimeMultiplier`](/keys/buildtimemultiplier/).
4. Divide by the house's [production speed](#power).
5. Multiply by the [multiple-factory adjustment](#more-than-one-factory).
6. For a [`Wall=yes`](/keys/wall/#scope-buildingtype) BuildingType, multiply by [`WallBuildSpeedCoefficient`](/keys/wallbuildspeedcoefficient/), unless the wall sets its own `BuildTime.Speed`.

### Production steps

The result sets the pace of the build, not its exact length. Divided by 54 and truncated, it gives the number of frames between production steps, kept between 1 and 255. The object takes 54 of those steps.

With every multiplier at 1, including `BuildSpeed` (the stock rules set `.7`), a unit costing 1000 credits gives 900 frames. Dividing by 54 gives 16 frames per step after truncation, so the unit finishes in 864 frames. At 15 frames a second that is 57.6 seconds, not the full minute its price suggests.

The 1-to-255 range on the step sets the shortest build at 54 frames (3.6 seconds) and the longest at 13,770 frames (about 15.3 minutes). With every multiplier at 1, every object costing under 120 credits takes the minimum, and every object costing 15,300 credits or more takes the maximum.

### More than one factory

Extra factories of a category can shorten its build times, depending on [`MultipleFactory`](/keys/multiplefactory/). The house counts its structures whose `Factory=` names the product's category, including ones switched off or still in buildup. For vehicles, naval factories count toward ships only and the others toward land vehicles only. The build time is multiplied by `MultipleFactory` once for each factory past the first, or by the product type's [`BuildTime.MultipleFactory`](/keys/buildtime.multiplefactory/) when it sets one and truncated after each multiplication. [`MultipleFactoryCap`](/keys/multiplefactorycap/) limits how many factories count; at `0` every factory counts.

| Factories | Multiplier at `MultipleFactory=0.8` | With `MultipleFactoryCap=3` as well |
| ---: | --- | --- |
| 1 | 1 | 1 |
| 2 | 0.8 | 0.8 |
| 3 | 0.64 | 0.64 |
| 4 | 0.512 | 0.64 |

A value of `1` changes nothing, and a value above `1` makes each extra factory lengthen build times. A value of `0` or below skips the adjustment. The stock rules set `0.8`.

### Power

A house short of power builds more slowly. Its build time is divided by its production speed, which [the power page](/systems/power/#production) sets from the house's power fraction and three rule keys: [`LowPowerPenaltyModifier`](/keys/lowpowerpenaltymodifier/), [`MinLowPowerProductionSpeed`](/keys/minlowpowerproductionspeed/) and [`MaxLowPowerProductionSpeed`](/keys/maxlowpowerproductionspeed/). A type can replace each of the three with [`BuildTime.LowPowerPenalty`](/keys/buildtime.lowpowerpenalty/), [`BuildTime.MinLowPower`](/keys/buildtime.minlowpower/) and [`BuildTime.MaxLowPower`](/keys/buildtime.maxlowpower/).

The speed is refreshed whenever the house's power is recalculated: when a structure is placed, lost, damaged, or switched on or off, even if the power balance does not change. A running build picks up the new step interval at that recalculation. A build also takes a fresh interval when it resumes from hold or suspension. Either way it keeps the step it had reached, so low power slows it in place without restarting it.

### Difficulty and campaign games

The `BuildTime=` in a country or difficulty section, and [`GameSpeedBias`](/keys/gamespeedbias/), change no build time. The country's kind multipliers in the list above do. The `Cost=` in a country or difficulty section changes no price, so neither changes what a build costs. [What a house pays](/keys/cost/#what-a-house-pays) lists the multipliers that do.

## Paying for it

The price is charged in installments as the steps advance. Each installment is the unpaid balance divided by the number of steps remaining, so rounding never gains or loses credits, and the balance is exactly zero when the object is finished.

A build stalls while the next installment is more than the house's credits plus its stored Tiberium. That step is undone, nothing is charged, and the step is tried again after the next interval, so the build continues as soon as the money arrives. A house may start or resume a build it cannot yet afford. The build makes no progress until the money is there.

Putting a build on hold charges nothing and keeps the step it had reached.

Canceling a build refunds what has been paid so far: the price minus the unpaid balance. It also deletes the unfinished object and frees its production slot. The refund uses the price at the moment of canceling, so if a price multiplier changed during the build, the refund does not match what was paid.

## The queue

Only a player's production slots have queues. A computer house's factory holds one object with nothing behind it.

An order placed while its slot is busy joins that slot's queue. The queue holds up to [`MaximumQueuedObjects`](/keys/maximumqueuedobjects/) entries, so at most one more than that number of objects of one category can be on order. An order is dropped if the queue is full or the type has reached its build limit, and a player-controlled house then hears [`ScoldSound`](/keys/scoldsound/).

A slot on hold also queues new orders. The exception is the type on hold: ordering it again resumes the held build instead of queuing a second one.

When the object in progress leaves the factory, is canceled, or becomes unbuildable, the first queued type starts as if it had just been ordered.

Structures never queue. The [sidebar](/systems/sidebar/#clicking-a-build-cameo) refuses a second order for a structure while another structure order is outstanding in the same slot, whether it is building, on hold, or finished and waiting to be placed. A defense has its own slot, so a structure order and a defense order do not refuse each other. While a structure is on order, the other structure cameos are drawn darkened; while a defense is on order, the other defense cameos are.

## Leaving the factory

After the last step the finished object waits in its slot. How it leaves depends on whether a player or a computer house built it.

A player's finished vehicle, aircraft or infantryman is announced and immediately tries to leave through a factory. A finished structure is announced and waits; clicking its cameo enters placement mode.

While every factory of its kind is switched off, a finished vehicle, aircraft or infantryman keeps waiting. Clicking its cameo then only repeats the exit attempt, which fails the same way.

If no factory of the house could build the object any more, even a switched-off one, clicking its cameo cancels and refunds the order, and EVA reports that there is no factory.

An exit attempt either succeeds, is temporarily blocked, or fails permanently. Success releases the object and clears the slot. For a player's vehicle, aircraft or infantryman, either kind of failure cancels and refunds the order, even a blockage the factory would soon have cleared. A structure is never canceled this way; it stays in the slot until it is placed.

A structure placed by hand appears on the chosen cell, plays the placement sound and clears the placement cursor. A firestorm wall, or a structure that lays a wall overlay, also fills the gap between itself and a nearby wall of the same house. If the chosen cell refuses the structure, it stays in the slot.

How a factory lets an object out depends on the factory:

- An aircraft appears on its pad. If the pad is already in radio contact with another aircraft, the new one appears at the edge of the playable area and flies in instead. During an ion storm, it appears on a nearby cell.
- A [`WeaponsFactory=yes`](/keys/weaponsfactory/) structure opens its door and clears whatever stands on its exit cell. While it is still unloading the previous object, it passes the next one to another idle structure of the same type, which lets it out through its own exit. In Ares rules, which declare [armor types](/systems/armor-types/), any idle `WeaponsFactory=yes` structure of the house with the same `Factory=` and `Naval=` settings will do. If no such structure is free, the attempt is temporarily blocked.
- A `Naval=yes` structure with `WeaponsFactory=yes`, such as a naval yard, releases a ship onto a water cell and does not use its door. The ship goes to the water cell out of the structure in the direction of its rally point when that cell is free, and otherwise to the water cell nearest the structure. If no water cell is free, the attempt fails permanently.
- Every other factory moves the object out of its footprint to an exit cell beside it. If it finds no exit cell, the attempt fails permanently. A [`GDIBarracks=yes`](/keys/gdibarracks/) or [`NODBarracks=yes`](/keys/nodbarracks/) structure starts the object at its [`ExitCoord`](/keys/exitcoord/) offset when the exit cell is its door cell.
- A factory lets out one vehicle or infantryman at a time. While it is still in radio contact with the last object to leave, the next attempt is temporarily blocked. [`Hospital=yes`](/keys/hospital/), [`Armory=yes`](/keys/armory/) and `WeaponsFactory=yes` structures are exempt.
- A refinery or weeder cannot release what it produces. A vehicle briefly appears south-west of it and heads off to harvest, but the order is then canceled and refunded, which removes the vehicle again. Infantry fail the same way.

When a barracks lets an infantryman out, every [`Cloning=yes`](/keys/cloning/) structure its house has on the map lets out a free copy of the same type, through its own exit cell and toward its own rally point. A copy that cannot get out at once is discarded. Copies are not copied again.

A jumpjet infantryman whose route to the rally point calls for flight skips the exit cell and flies straight to the rally point. It releases the factory's radio contact at once, so the next object can leave. Other infantry, and jumpjets with a nearby rally point or none, walk to the exit cell as usual.

For a computer house, a vehicle or infantryman leaving through an exit cell (from any factory except a `WeaponsFactory=yes` one) moves to that cell first. The base position its house chooses for it is queued next and becomes the area it guards. If the house has no valid position, the object only clears the factory.

A computer house's factories retry exits on their own and treat the outcomes differently:

- A temporary blockage waits [`PlacementDelay`](/keys/placementdelay/) minutes before the next attempt.
- A permanent failure cancels and refunds the order.

A computer factory never keeps a build on hold. If its build is put on hold or suspended, the factory cancels and refunds it.

An idle computer factory starts the house's next choice for its category once the house has more than 10 credits, counting stored Tiberium.

### Buildup

A newly placed structure plays its construction animation before it opens. It tells the structure that built it when construction begins, which starts a [`ConstructionYard=yes`](/keys/constructionyard/) structure's [`PreProductionAnim`](/keys/preproductionanim/). It tells the builder again when the animation ends, and then opens.

[`BuildupTime`](/keys/builduptime/) sets the animation's length in minutes. It is divided evenly across the animation's steps: half the number of frames in the [buildup art](/keys/buildup/), or [`GateStages`](/keys/gatestages/) plus one for a [`Gate=yes`](/keys/gate/) type. Like the build times above, the minutes are counted at 15 frames a second. A type with no buildup art opens at once.

A structure hands over what comes with it only when it opens. A [`FreeUnit`](/keys/freeunit/) vehicle or infantryman appears beside the structure, and a free aircraft appears on the structure itself. If a free object cannot be placed anywhere, the house gets its price back instead.

A structure present at scenario start hands over no `FreeUnit`.

A [`HoverPad=yes`](/keys/hoverpad/) structure also receives the first [`PadAircraft`](/keys/padaircraft/) entry, unless [`SeparateAircraft=yes`](/keys/separateaircraft/) is set or the structure's [`FreeUnit`](/keys/freeunit/) is an aircraft. A captured structure hands over neither.

## Rally points

A structure whose [`Factory=`](/keys/factory/) is `UnitType`, `InfantryType` or `AircraftType` can hold a rally point. Select it and click the ground to set one. Holding the force-move key instead gives the structure a move order, which packs up a structure that names an [`UndeploysInto`](/keys/undeploysinto/) type.

The rally point is not always the clicked cell. The engine records the nearest cell to it where infantry could stand, or where an aircraft could fly for an aircraft factory, searched within the structure's movement zone. A `Naval=yes` structure searches for a cell an amphibious unit can enter instead, so a water cell can be its rally point. If there is no such cell, no rally point is set. With [EVAMD.INI](/formats/eva-ini/), the owner hears `EVA_NewRallyPointEstablished` when a rally point is set.

The cursor refuses some cells outright: any cell outside the playable area and, except for an aircraft factory, a cell in another movement zone or on ground that is not passable land.

What the departing object does with the rally point depends on the factory:

- An aircraft heads for it as soon as it appears, whether on its pad or at the edge of the playable area. During an ion storm the aircraft appears on a nearby cell and ignores the rally point.
- A [`WeaponsFactory=yes`](/keys/weaponsfactory/) structure passes it to the vehicle, which heads for it once it has cleared the building. A harvester or weeder then starts harvesting from there.
- A barracks, [`Hospital=yes`](/keys/hospital/) or [`Armory=yes`](/keys/armory/) structure passes it to the infantryman, who walks to the exit cell first and heads for the rally point the next time he is idle.
- Every other factory ignores it. A `Factory=UnitType` structure with [`WeaponsFactory=no`](/keys/weaponsfactory/) accepts a rally point, but the vehicles it releases stop on the exit cell.

If a departing object belongs to a house a player controls and its type cannot be ordered into the shroud, the object ignores a rally point that is still shrouded for that player and leaves as if the factory had no rally point. That covers a type with [`MoveToShroud=no`](/keys/movetoshroud/), the default for aircraft types, and a subterranean type while [`AllowShroudedSubteranneanMoves=no`](/keys/allowshroudedsubteranneanmoves/). The check is made as each object leaves, so the rally point works again once the player uncovers that ground.

A structure stores its rally point as its move destination, so a structure that undeploys passes the rally point to the vehicle it becomes.

## When a factory is lost

Destroying a computer house's factory cancels and refunds whatever that factory was building. For a player, the build in the matching slot is canceled and refunded only if no remaining structure of the house could build it.

Capturing a factory cancels whatever it was building for a computer house before the transfer. The factory then moves from one house's factory count to the other's.

A house re-examines its production slot for a category when a factory of that category is placed, leaves the map, is captured, or is switched on or off. A unit factory belongs to the ship slot when its `Naval=` flag is set, and to the vehicle slot otherwise, so a naval yard re-examines the ship slot. A capture makes both houses re-examine the slot. Only a player's production slots are re-examined, and these rules apply in order:

1. Queued types that nothing the house owns could build, even in theory, are dropped from the queue.
2. An object in progress that nothing could build any more is canceled and refunded, and the queue advances.
3. An object that could be built in theory but not now, because every factory that could build it is switched off, is suspended. It keeps its step and the credits already paid.
4. An object that can be built again restarts, unless the player put it on hold.

A slot left with nothing in progress and nothing queued is then discarded.

A computer house's factory production is not re-examined. It ends when the structure is destroyed or captured, or when the factory cancels a build that has stopped making progress.

When a computer house cannot make money, it [sells its base for a replacement refinery or harvester](/systems/ai-base-building/#power-and-money-interventions) and cancels every build it has running. Handing a house over to the computer cancels its builds as well.
