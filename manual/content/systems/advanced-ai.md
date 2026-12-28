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

`ComputerAI=Advanced`, called **Tactician** in the lobbies, is the third [Computer AI](/systems/ai-base-building/#the-computer-ai-option). It keeps what [Improved](/systems/ai-base-building/#the-computer-ai-option) does for base defenses and superweapons, and decides by itself what to build, which units to make, and when and where to attack. It gets no extra money, builds at the same speed and sees no more than its objects do.

Much of the design follows the Advanced AI by Rampastring in [Vinifera](https://github.com/Vinifera-Developers/Vinifera): building by need, attacks as named tactics, and weighing both armies before an attack. The code is our own.

## What it knows

The computer player keeps a record of each enemy object it has seen: the type, the place, the condition and when it was last in sight. About once a second it adds what its own objects see now, and its allies' under [`AllyReveal`](/keys/allyreveal/). An object that hits one of its own shows itself as well. A spy satellite shows everything.

- A cloaked object is not seen unless a sensor covers its cell, and neither is a disguised one.
- A structure stays on the record until its place is in sight again and it is gone.
- A unit counts in full for 30 seconds after it was last seen, then less and less until it is forgotten after 6 minutes.

Decisions about the base, the units and the attacks read this record and not the enemies' real objects. Superweapons still pick their targets as with Improved.

The computer player knows the map: where the ore lies, where units can drive, and the starting places of the map, though not who started where.

## The base

The next structure is the first of these needs that is not met. The house builds a missing prerequisite first.

1. Power, when the base draws more than it makes. A plant also comes before any structure that would cause that.
2. A barracks, when more than 5,000 credits are at hand, and two base defenses when enemies are near.
3. A refinery, a war factory, and a second refinery.
4. Two base defenses in any case, and a second barracks and more war factories while those it has are busy and much money is left.
5. A third refinery while there is ore for it, the radar and a second war factory. With more than 30,000 credits, the radar and the technology center come first.
6. More base defenses, for each few minutes of the match, for the known enemy army and for structures lost lately.
7. From the fifth minute on, what its country needs to build another MCV, a [`BaseUnit`](/keys/baseunit/).
8. More refineries: about one for each 10,000 credits of ore within 32 cells, and at most five.
9. The technology center, then more war factories and barracks when all of them are busy and money is left.
10. Everything else its side can build, the cheapest first, when it can be paid at once.

A house that lost its last construction yard builds an MCV as soon as it can. With more than 30,000 credits it builds one for a second yard.

A structure that finds no room in the base is left out for two minutes.

Refineries go to the side of the base where the most ore lies. The kind and the place of a base defense are picked [as with Improved](/systems/ai-base-building/#the-computer-ai-option). A structure the house lost is not rebuilt by itself: it comes back when it is needed.

## The units

Each type is rated by how well its price trades against the enemies on the record, from its weapons' damage, [`Verses`](/keys/verses/), rate of fire and range, its armor and its strength. Enemies it has not seen are stood in for by what its own side can build. A type the house has many of counts for less, so the army stays mixed. Prerequisites and build limits hold as they do for a person.

Types whose weapons do no ordinary damage, such as mind controllers and spawners, are not rated and not built, and neither are flying transports.

## Attack plans

The army gathers at a rally point in front of the base. The computer player picks a plan, builds the army toward it and sends an attack when the plan's conditions are met. An attack goes around known defenses, stops on the way until everyone has caught up, closes up in front of the target and looks again before it strikes. It turns back when the odds fall below the plan's `Retreat`, and joins the army at the rally point again.

While the enemies are known to have an army, a fifth of the reserve stays at home, and a plan with a `MaxValue` takes half of it at most. The reserve meets enemies that come near the base, and attacks that have not begun turn back when it is too weak.

`[AdvancedAIPlans]` lists the plans, and a section of the same name describes each. Without the list, the built-in plans `Raid`, `Push` and `Strike` apply. A listed plan that is built in keeps the values its section does not set.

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
| `Retreat` | `60` | The odds at which it turns back. |
| `Patience` | `240` | The seconds it waits for these odds. After that, even odds will do, and each further wait of this length lowers them by 10, down to 70. |
| `Pause` | `30` | The seconds until the next attack can set out. |
| `Mix.AntiArmor`, `Mix.AntiInfantry`, `Mix.AntiAir`, `Mix.Siege`, `Mix.Raider` | `0` | How much more a type of that role is worth while the army is built for this plan, in percent. |

The roles come from the types: anti-armor and anti-infantry from the `Verses` of its weapons against heavy and no armor, anti-air from a projectile with [`AA`](/keys/aa/), siege from a range of 9 cells or more, raider from a `Speed` of 8 or more.

When no enemy can be reached by land, as on an island map, the house makes [AI teams](/systems/ai-team-production/) as Improved does and the plans have no effect. An empty plan list does the same.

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
