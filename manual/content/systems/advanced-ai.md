---
title: The advanced computer player
summary: "How the computer player behind ComputerAI=Advanced scouts, builds its base by need, picks its units and attacks by plans that mods can change."
category: ai-teams
keys:
  - ComputerAI
  - AdvancedAIOrders
related:
  - type: system
    id: ai-base-building
  - type: system
    id: ai-team-production
---

`ComputerAI=Advanced`, called **Tactician** in the lobbies, is the third [Computer AI](/systems/ai-base-building/#the-computer-ai-option). It keeps what [Improved](/systems/ai-base-building/#the-computer-ai-option) does for base defenses and superweapons, and decides by itself what to build, which units to make, and when and where to attack. It gets the same money as the other computer players of its difficulty, by [`MultiplayerAICM`](/keys/multiplayeraicm/), builds at the same speed and sees no more than its objects do.

Much of the design follows the Advanced AI by Rampastring in [Vinifera](https://github.com/Vinifera-Developers/Vinifera): building by need, attacks as named tactics, and weighing both armies before an attack. The code is our own.

## What it knows

The computer player keeps a record of each enemy object it has seen: the type, the place, the condition and when it was last in sight. About once a second it adds what its own objects see now, and its allies' under [`AllyReveal`](/keys/allyreveal/). An object that hits one of its own shows itself as well. A spy satellite shows everything.

- A cloaked object is not seen unless a sensor covers its cell, and neither is a disguised one.
- A structure stays on the record until its place is in sight again and it is gone.
- What stands under an enemy's gap generator is seen only by an object that looks at it, even with a spy satellite.
- A unit counts in full for 30 seconds after it was last seen, then less and less until it is forgotten after 6 minutes.

Decisions about the base, the units, the attacks, the superweapons and the main enemy read this record and not the enemies' real objects. This is all it knows without having seen it:

| What | Used for |
| --- | --- |
| The ore on the map, how much is left of it included | Where refineries and further construction yards go. |
| The ground, bridges included | Ways for the army, room for structures. |
| The starting places of the map, though not who started where | Where to scout and to look for the enemy. |
| Which players are its enemies, and which of them are defeated | Whom to fight. |

The main enemy is the one with the most known structures, those near the base before others, and stays the same until another is clearly ahead.

## The base

The next structure is the first of these needs that is not met. The house builds a missing prerequisite first.

1. Power, when the base draws more than it makes. A plant also comes before any structure that would cause that.
2. A barracks, when more than 5,000 credits are at hand, and two base defenses when enemies are near.
3. A refinery, a war factory, and a second refinery.
4. Two base defenses, and four with more than 30,000 credits. In the first 12 minutes these wait until enemies are near or a structure is lost.
5. A third refinery while there is ore for it, the radar and a second war factory, and more factories while those it has are busy and much money is left.
6. More base defenses, for each few minutes of the match, for the known enemy army and for structures lost lately.
7. From the fifth minute on, what its country needs to build another MCV, a [`BaseUnit`](/keys/baseunit/).
8. More refineries: about one for each 10,000 credits of ore within 32 cells, and at most five. Ore more than 10 cells from the yard counts for less, down to 30 percent of its worth at the edge.
9. The technology center, which comes before further defenses from the tenth minute on, and from the twelfth minute on a structure with a superweapon that strikes the enemy, when 2,000 credits are left after it.
10. More war factories and barracks when all of them are busy and money is left.
11. Everything else its side can build, the cheapest first, when it can be paid at once. Upgrades of a structure ([`PowersUpBuilding`](/keys/powersupbuilding/)) belong to this when they bring a superweapon or a support power, one of each.

With more than 12,000 credits, the house lacks factories to spend them in. After the first refinery and war factory it then builds, in this order: a second war factory, a second barracks, a second refinery, a base defense, a third barracks, a third refinery and a second defense. When its best vehicle is rated 30 percent better than its best soldier, the second refinery and up to four war factories come before the second barracks. A fourth barracks and a third war factory follow when all of those it has are busy. It builds no refineries beyond the first with more than 100,000 credits. None of this holds for a house that fights with ships.

Under [`AllowParallelAIQueues=no`](/keys/allowparallelaiqueues/), which Mental Omega sets, one factory of a kind works at a time and each further one makes it faster. A house with more than 30,000 credits then builds up to eight barracks and seven war factories, with the radar, the technology center, four defenses and what the MCV needs in between.

When a type the house cannot make yet is rated 25 percent better than the best one it can, the structures that type needs come early, as soon as it has a war factory and two refineries and three times their price at hand. With more than 12,000 credits they come before the first defense or the third barracks.

It keeps one harvester more for each refinery than [`HarvestersPerRefinery`](/keys/harvestersperrefinery/) gives a Hard computer player, except with more than 100,000 credits. It makes no more than one harvester for each 2,000 credits of ore in reach, though always two.

With more than 30,000 credits come what the MCV needs, four defenses, four war factories, the radar, the technology center and a structure with a superweapon that strikes the enemy after that.

A house that lost its last construction yard builds an MCV as soon as it can. It also builds one for a second yard with more than 30,000 credits, and for a third with more than 120,000.

When less than 1,500 credits of ore are left in reach of its yards and no other field is free, the house builds no more harvesters and refineries. Once its money is gone as well, it sells its other refineries, then war factories and barracks beyond the first of each, spare power plants and what else its army does not need, one every 13 seconds. The last refinery and the construction yard are sold after 5 more minutes.

When less than 14,000 credits of ore are left in reach of its yards, it looks for the next field: at least 7,000 credits, near the base, and no known enemy structure within 28 cells. An MCV goes there, and a refinery follows. An MCV that finds no room within 4 cells drives on to the nearest place that has it.

A structure on land goes where a free border around it is left. When there is no such place, it goes on any free ground that touches the base. The house does not pick a place in front of a factory's exit, on the straight way between a refinery and the nearest ore, or where the structure would cut the free ground around it in two. A factory also needs free ground in front of its own exit, and a refinery where its harvesters unload; parked civilian vehicles count as obstacles there and on the place itself. When every place would narrow a way, the first war factory and the first refinery take one all the same, as long as their own exit stays free. A structure without a place is left out for two minutes.

Refineries go to the side of the base where the most ore lies. When the nearest free place is more than 18 cells from the middle of that ore, no refinery is built for that ore alone during the next 5 minutes. The kind and the place of a base defense are picked [as with Improved](/systems/ai-base-building/#the-computer-ai-option). A structure the house lost is not rebuilt by itself: it comes back when it is needed.

## The units

Each type is rated by how well its price trades against the enemies on the record, from its weapons' damage, [`Verses`](/keys/verses/), rate of fire and range, its armor and its strength. Enemies it has not seen are stood in for by what its own side can build. A type the house has many of counts for less, so the army stays mixed. What a type destroyed and lost in this match counts as well: a type that keeps dying for nothing is made less, down to 15 percent of its rating, and one that does well more, up to 200 percent. Prerequisites and build limits hold as they do for a person. With 300 soldiers and vehicles the house makes no more until some are lost.

When the best vehicle is rated 30 percent better than the best soldier, or the other way round, the money goes to the better one: the other factories wait while there is less at hand than the better ones spend in 4 minutes. Otherwise soldiers on foot are at most 40 percent of the army once there is a war factory, 70 percent with more than 10,000 credits, and any part of it with more than 12,000. A type trades at 400 percent at best, which is also what counts against an enemy that cannot harm it. For a type that flies, such an enemy counts as an even trade. A house makes no aircraft once its best type destroyed clearly less than it cost, unless its army cannot walk to the enemy.

A type with a weapon of its own for the deployed state, by [`DeployFire`](/keys/deployfire/), is rated as if it were deployed for 15 percent of each fight. A weapon that strikes the ground around the soldier does not count, because it hits friends as well.

Some weapons count by other rules:

- A soldier with [`C4`](/keys/c4/) counts as harming each structure that charges can be planted at, and one that calls in aircraft as harming all of them.
- A mind controller counts by the strength of the units it can take over, up to four of them. Enemies that are [`ImmuneToPsionics`](/keys/immunetopsionics/) do not count. What it takes over goes on its record at its price, and it gets no further target while it holds as many as it can.
- A vehicle that launches missiles or aircraft counts by what these do, more with a longer range, and a third of that against units, as those rarely stand still.
- Types whose weapons do none of this, such as those that erase, infect or confuse their target, are not rated and not built. Neither are flying transports.

An army worth 6,000 credits or more also gets the expensive vehicles of its side. Vehicles that need a technology center and cost more than the average of the rated ones count twice until they are a quarter of the army, and the house starts one with a third of its price at hand. The time a factory needs counts beside the price, the more so the more money is at hand: all factories together spend it in about eleven minutes. With 400,000 credits an object is rated almost by its build time alone, so the expensive units come first where money hardly matters, as in Mental Omega.

### Heroes

A type with a [`BuildLimit`](/keys/buildlimit/) of 1 is a hero, whatever it is called. The house makes it before others of its kind once its army is worth four times as much and it has not done badly in this match.

- A hero does not scout or guard the base alone. In an attack it returns to the others when four or fewer of them are near it.
- One that heals by itself walks back behind the army when it is below half of its strength, and joins in again at 90 percent. A vehicle goes to a depot.

## Attack plans

The army gathers at a rally point in front of the base, on open ground within 10 cells of the way to the enemy. Its soldiers stay off ore, off the straight way between a refinery and the nearest ore, away from the exits of factories, and off the places where planned structures are to stand. The rally point stays where it is for at least 3 minutes, unless structures or ore leave it less than half of the ground around it. The computer player picks a plan, builds the army toward it and sends an attack when the plan's conditions are met. An attack goes around known defenses, stops on the way until everyone has caught up, closes up in front of the target and looks again before it strikes. It turns back when the odds fall below the plan's `Retreat`, and joins the army at the rally point again. While the fights of the last minutes destroyed more than they cost, it goes on against worse odds, down to a third of `Retreat`.

- The army waits and marches in lines: vehicles that fight armor in front, soldiers behind them, weapons of 9 cells or more last.
- The more soldiers an attack has, the wider its lines are, from three columns below 12 soldiers to eleven from 160 on.
- Those who are more than 18 cells behind when an attack strikes do not walk into the fight one by one. Five or more follow as a group of their own, and fewer go back to the rally point.
- An attack that meets too many defenders waits 80 seconds for help before it turns back, and the next attack goes to help one that is under way. When the army is worth more than twice the enemies' known one, the next attack goes somewhere else instead.
- The odds of an attack count the enemies known at its target and a third of the known ones elsewhere, as some of those come to help. Until its first attack on the ground has arrived, the computer player takes the enemies to have an army worth as much as its own, and four fifths of what it does not know of it to stand at the target. After each attack it corrects its estimate by the most enemies that were around its soldiers at one time, between half and three times. When its patience is over, half of what it adds counts, then a third, and so on. In an army that has waited three times its patience, half of the guess at unseen enemies counts, and from the fourth time on none of it: enemies with a large army would have shown it by then.
- A house keeps books of the units it destroyed and lost. An enemy should have made about as many units as the house itself, so what it has left is taken to be that less what the house destroyed. When this and the known army are both less than a third of the house's own army, it is far ahead: it then keeps no home guard, makes no pause between attacks, does not count on enemies it has not seen, and splits its army into up to five attacks at a time, each worth three times what the enemies should have left.
- An army that has not attacked for 3 minutes also takes a target with few guards when the odds at the other one are too low, and goes with less than the plan's `MinValue`, down to 3,000 credits.
- An attack of 20 soldiers or more turns back when fewer than 40 percent of them are left, unless its odds are still 200 or better.
- In a battle, on the attack and at the base, each soldier shoots at the armed enemy in its reach that falls soonest for its price, and no more of them shoot at one enemy than it takes. They leave a target only for one that is worth half as much again.
- When three or more of its soldiers outrange a defense at the target, these shoot first, for up to 90 seconds.
- Soldiers that fly attack as a group of their own. Only enemies that can shoot at aircraft count in their odds and on their way.
- Engineers follow the attacks of plans that ask for them, and take factories and refineries that no enemy guards. The house trains no more of them for its attacks once it has lost engineers worth more than one of them and the structures they took together.
- Vehicles of 700 credits or more go to a depot when they are down to 45 percent of their strength, four at a time.

## Superweapons and support powers

Every power is aimed by what it does and what the house has seen, not by its name.

| Power | Where the house uses it |
| --- | --- |
| Nuclear missile, lightning storm and others with the `SW.AITargeting` of these | Where a blast destroys the most that is known, structures above all. |
| Psychic Dominator, Genetic Mutator | The most valuable crowd of enemy units or soldiers in sight now. |
| Iron Curtain | Its own vehicles in a fight, where it covers the most of them, once they are worth more than 1,700 credits. Soldiers there count against it with twice their price, as they do not survive it. |
| Powers with `SW.AITargeting=IronCurtain`, such as the Rage Inductor and the Kinetic Barrier in Mental Omega | Its own soldiers or vehicles in a fight, whichever the power affects, where its area covers the most of them. |
| Force Shield | Its most expensive structure below 60 percent of its strength, when known enemies worth 3,000 credits are within 9 cells. |
| Chronosphere | Up to nine vehicles of the reserve worth 2,500 credits or more. They close up side by side while an attack is 30 cells or more from home, and are sent into it when it strikes. |
| Paradrops | Beside the known enemy structure with the least guard. |
| Spy planes, psychic reveals | The part of the enemies' ground that was out of sight the longest. |

Powers with `SW.AITargeting=None` are left alone, as their author asks for it.

## Engineers and spies

- An engineer takes structures of nobody that need one, such as oil derricks, in the part of the map the house has looked at. Those that make money count up to 60 cells from the base, others up to 35. Structures that a known enemy watches, or that are nearer to a known enemy structure than to the base, are left alone. Two engineers at most are under way, and one that did not arrive is followed by another after 4 minutes.
- A house with an army worth 15,000 credits and 3,000 credits to spare trains a spy and sends it into the known enemy structure that gives the most: a war factory, barracks or technology center it has not been in yet, then a superweapon, a refinery or a power plant. The next one follows after 4 minutes. Dogs near a structure count against it.

## Weapons that hit friends

A shot that strikes an area of a cell or more is not fired at a target on the ground when it would take too much from the shooter's own side. The computer player adds up the credits it takes from each object in its [`CellSpread`](/keys/cellspread/), at that object's distance. An aircraft, and a weapon of 9 cells or more, has to take three times as much from the enemies as from friends; any other weapon has to take at least as much. Friends whom the warhead spares, by [`AffectsAllies`](/keys/affectsallies/) or [`AffectsOwner`](/keys/affectsowner/#scope-warheadtype), do not count, and base defenses always fire.

## Deployed soldiers

Soldiers and vehicles whose deployed weapon is the better one against the enemies in its reach deploy while they wait, guard the base, close up in front of a target, shoot at a defense from afar or attack. They pack up when nothing has been in reach for 4 seconds, and before the army moves on.

- The deployed weapon has to do at least a fifth more damage than the other one, counted against each enemy in reach. Who is deployed stays so until it does a tenth less.
- Nobody deploys within 4 seconds of packing up, or packs up within 6 seconds of deploying, except to move on.
- A soldier that tanks can crush only while it walks, by [`DeployedCrushable`](/keys/deployedcrushable/#scope-infantrytype), deploys earlier when one is near.
- A weapon that strikes the ground around the soldier, such as radiation, is used only when it takes three times as much from the enemies as from friends within 4 cells of its reach.
- Nobody deploys on a bridge, in front of a factory's exit or on the way between a refinery and the ore.

Vehicles that become another type when they deploy, by [`Convert.Deploy`](/keys/convert.deploy/), and soldiers that fire once and stand up again, by [`UndeployDelay`](/keys/undeploydelay/), do not do this by themselves.

## Defense

While the enemies are known to have an army, 6 percent of the reserve stay at home, and 13 percent in the first 9 minutes. A plan with a `MaxValue` takes half of the reserve at most, and none sets out before the base has two defenses. The reserve meets enemies that come near the base, and when it is too weak, attacks that have not begun turn back, except from enemies worth less than a fifth of them. When eight or more of its nearest soldiers are sure to win, only these go. As long as the nearest ones who stay have odds of 180, the others are free to attack at the same time. They leave no home guard then, and prefer the structures of the player whose soldiers are at the base.

Up to twelve soldiers stand 6 cells from the construction yards and factories, on different sides of each. Those who kill an engineer soonest for their price come first. The house trains one of these for each yard, war factory and barracks and one more, at most three; for most sides that is a dog. Between two and six of the nearest soldiers go after each engineer, spy, thief or transport that is seen within 18 cells of the base, fewer when there are several of them.

Soldiers also go to meet engineers, spies, thieves and loaded transports that come closer while they are still 18 to 40 cells outside the base. Two to eight of those within 35 cells go, and only when they are worth twice the enemies who come along.

When an engineer that walks closer is within 2 cells of a structure it can take, and no soldier or defense near can kill it in time, the house sells the structure. It sells one structure for each engineer.

A house without a construction yard and with no way to get one sends out everyone it has, and does not call them back.

## The plans

`[AdvancedAIPlans]` lists the plans, and a section of the same name describes each. Without the list, the built-in plans `Raid`, `Push` and `Strike` apply. `Raid` has a `Weight` of 0, so that only the raider style picks it. A listed plan that is built in keeps the values its section does not set.

```ini title="rulesmd.ini"
[AdvancedAIPlans]
0=Push
1=EarlyRaid

[EarlyRaid]
Target=Economy
Weight=150
MinTime=180
MaxTime=900
MinValue=1800
MaxValue=3500
MinSpeed=7
Odds=140
Mix.Raider=50
```

| Key | Default | Meaning |
| --- | --- | --- |
| `Target` | `Base` | What to attack: `Base` for any structure, `Economy` for refineries and harvesters, `Factories`, or `Defenses`. Other structures still count when they are much nearer. |
| `Weight` | `100` | How often the plan is picked, against the others that are possible. |
| `MinTime`, `MaxTime` | `0` | The seconds of the match between which it can be picked. A `MaxTime` of `0` sets no end. |
| `MinValue` | `4000` | The army to gather first, in credits. |
| `MaxValue` | `0` | The most it takes along, in credits; `0` for everything but the home guard. |
| `MinSpeed` | `0` | The lowest [`Speed`](/keys/speed/) that may come along. |
| `Odds` | `130` | What the force must be worth against the known enemies at the target, in percent. |
| `Retreat` | `45` | The odds at which it turns back. |
| `Patience` | `240` | The seconds it waits for these odds, counted from the last attack on the ground. After that, odds of 120 will do, and each further wait of this length lowers them by 10, down to 100. A plan with a `MaxValue` gives way to another one instead. |
| `Pause` | `30` | The seconds until the next attack can set out. |
| `Engineers` | `0` | The engineers to train for the attack. `Push` and `Strike` have `3`. |
| `Mix.AntiArmor`, `Mix.AntiInfantry`, `Mix.AntiAir`, `Mix.Siege`, `Mix.Raider` | `0` | How much more a type of that role is worth while the army is built for this plan, in percent. |

The roles come from the types: anti-armor and anti-infantry from the `Verses` of its weapons against heavy and no armor, anti-air from a projectile with [`AA`](/keys/aa/), siege from a range of 9 cells or more, raider from a `Speed` of 8 or more.

When every known enemy structure stands on water out of the army's reach, an army worth 8,000 credits and twice the known enemy one makes room for others: the house builds a naval yard and makes only ships, aircraft and units with weapons of 9 cells or more. Structures that an attack could not wear down for a minute count as out of reach too, for the next 6 minutes. Attacks by air and over land count apart.

With an empty plan list the house makes [AI teams](/systems/ai-team-production/) as Improved does.

## Islands and ships

When neither a known enemy structure nor another starting place of the map can be reached by land, the house is on an island. It looks again every 17 seconds, so a bridge that is destroyed or repaired changes this.

- Only soldiers and vehicles that cross the water by themselves, by [`MovementZone`](/keys/movementzone/), and those that fly join the attack plans and scout. They have to harm structures, which a dog does not. The ways of an attack lead over land and water.
- Of all others the house keeps a guard worth about 5,000 credits. It trains no engineers for attacks.
- It builds a naval yard after the first war factory, on the water within [`AINavalYardAdjacency`](/keys/ainavalyardadjacency/) of the base that has the most enemy places on its shores. A pond that leads nowhere gets none. With more than 15,000 and 30,000 credits it builds a second and a third. One that does not fit when it is finished is tried again 2 minutes later.
- It builds what its first ship with a reach of 12 cells or more needs, such as the technology center, before further factories.

A naval yard works beside the war factories. Ships are rated like all other units, and those with a reach of 12 cells or more count twice on an island. Ships that launch aircraft or missiles are rated by what these do. A ship that [`LandTargeting`](/keys/landtargeting/) keeps from firing at land is not rated against what stands there.

The ships wait off the naval yard and meet enemies that come within 26 cells of it or of the base. From 3,500 credits on they set out together when their odds are 130 or better, against what enough of them can hit from the water, and otherwise to look for the enemy. Each 3 minutes of waiting lower the odds they want by 15, down to 70. At odds below 50 they turn back, and set out again only from home. Structures they could not harm for 70 seconds are left alone for 6 minutes. A remembered structure that is gone stays a target of ships and aircraft until they or others see the place.

Where the enemies can be reached by land, the house builds a naval yard only once it has seen armed enemy ships within 40 cells of its base, and then only as many ships as it takes to stay half as strong again as those it has seen.

The house does not load its other soldiers into transports, and does not settle or take structures on other islands.

## Playing styles

A style changes what the computer player prefers, and nothing about money, speed, strength or sight. Each style changes the values of the attack plans, those of mods included. The host picks it as Style in [the window of a computer player](/systems/skirmish-setup/), and a launch file sets it for a seat under [`[HouseComputerStyle]`](/formats/spawn-ini/#who-is-playing).

Random, the default in the rooms, draws one of the four styles when the match starts, from the seed of the match and the seat of the computer player. Every machine of a network game and a replay therefore get the same one. The room shows only that the style is random. A computer player that takes over the house of a person is balanced, and so is one from a launch file, a save or a replay that names no style.

| | Balanced | Rusher | Defender | Raider |
| --- | --- | --- | --- | --- |
| Base defenses | 100% | 60% | 200% | 100% |
| Soldiers kept at home | 100% | 50% | 150% | 100% |
| `MinTime` | 100% | 60% | 150% | 75% |
| `MinValue` | 100% | 60% | 150% | 100% |
| `Odds` | 100% | 85% | 115% | 100% |
| `Retreat` | 100% | 80% | 120% | 100% |
| `Patience` | 100% | 60% | 130% | 100% |
| `Pause` | 100% | 70% | 100% | 60% |
| `Weight` of plans with a `MaxValue` | 100% | 100% | 30% | 400%, and 240 more |

A rusher builds its second war factory before its third refinery. The raids of a raider have no `MaxTime`.

## Difficulty

Difficulty changes how well the computer player carries this out, and nothing about money, speed or strength.

| | Easy | Medium | Hard |
| --- | --- | --- | --- |
| Attacks at once | 1 | 2 | 3 |
| Seconds until it answers a threat | 6 | 3 | 1 |
| Seconds between two looks at the plans | 13 | 6 | 3 |
| Scouts | 1 | 1 | 2 |
| Second-best units | 35% | 15% | never |

[`AdvancedAIOrders`](/keys/advancedaiorders/) limits the orders its army gets each second.
