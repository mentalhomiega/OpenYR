---
title: A computer player that plans its attacks
category: feature
release: 0.2.0
targets:
- type: system
  id: advanced-ai
  effect: added
- type: key
  id: AdvancedAIOrders
  effect: added
- type: key
  id: ComputerAI
  effect: changed
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

The third Computer AI, Tactician, scouts, builds its base by need, picks units against what it has seen, and gathers its army before it attacks. Until its first fight it takes the enemy's army to be as large as its own, and it learns from each attack how many more enemies to expect at the next. Nearly the whole army goes along to an attack, and what the factories make meanwhile defends the base.

- **Fighting:** Its soldiers shoot at the armed enemy in their reach that falls soonest, deploy where that makes their weapons better, and do not bomb their own side. An army or an air attack leaves a target it could not destroy alone for a while. When it is far ahead, it sends several attacks at once.
- **Economy:** It builds refineries and harvesters by the ore its base can reach, one harvester more for each refinery than the other computer players, and settles at new ore when its own runs low. With much starting money it builds several barracks, refineries and war factories before its base defenses. It rates units by their build time as well when it has much money, lets its money go to the better of its factories, and builds early what better units need. When the ore is gone, it sells structures for a last army.
- **Units:** It makes the heroes and the expensive units of its side, takes them out of a fight when they are badly hurt, and makes no more of the types that lose more than they destroy.
- **Special weapons:** It uses spies, engineers, the Chronosphere, the Iron Curtain and support powers, and aims its superweapons only at what it has seen.
- **Engineers of the enemy:** It guards its yards with dogs, meets engineers, spies and loaded transports on their way, and sells a structure that an engineer is about to take.
- **Islands:** It builds a fleet there, and attacks across the water with ships, aircraft and units that float or swim.

The window of a computer player in the room has a Style choice for the Tactician: Random, Balanced, Rusher, Defender or Raider. A style changes how early and with how much it attacks, how many defenses it builds, how many soldiers stay at home and whether small groups raid harvesters. Random, the default, picks a style in each match, the same on every player's machine. Saves, replays and presets keep the choice, and a launch file sets it under `[HouseComputerStyle]`.

Mods can add attack plans of their own.
