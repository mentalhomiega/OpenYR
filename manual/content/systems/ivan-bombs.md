---
title: Ivan bombs
summary: "How a soldier's IvanBomb weapon fixes a time bomb to its target and when the bomb goes off."
category: combat-targeting
keys:
  - IvanBomb
  - IvanBomb.Delay
  - IvanBomb.Damage
  - IvanBomb.Warhead
  - IvanBomb.AttachSound
  - IvanBomb.TickingSound
  - IvanBomb.Image
  - IvanBomb.Detachable
  - IvanBomb.DetonateOnSell
  - IvanBomb.DestroysBridges
  - IvanBomb.CanDetonateTimeBomb
  - IvanBomb.DeathBomb
  - IvanBomb.DeathBombOnAllies
  - IvanBomb.CanDetonateDeathBomb
  - IvanTimedDelay
  - IvanDamage
  - IvanWarhead
  - IvanIconFlickerRate
  - BombTickingSound
  - BombAttachSound
  - Ivan
  - Bombable
  - BombDisarm
  - BombSight
  - CanDetonateTimeBomb
  - CanDetonateDeathBomb
related:
  - type: system
    id: capture
---

A soldier whose weapon has an [`IvanBomb=yes`](/keys/ivanbomb/) warhead fixes a time bomb to what it hits instead of damaging it. Only infantry plant bombs, except in Ares rules, which declare [armor types](/systems/armor-types/): there vehicles, aircraft and structures with such a weapon plant them too. An object carries one bomb at a time; an Ivan bomb weapon does not fire at an object that already has one.

```ini title="rulesmd.ini"
[MyIvanBomber] ; example Weapon
Warhead=MyIvanBomb

[MyIvanBomb]
IvanBomb=yes

[CombatDamage]
IvanTimedDelay=450   ; the bomb goes off 450 frames after it is planted
IvanDamage=450
IvanWarhead=MyIvanWH
```

## Settings of one weapon

A weapon with an `IvanBomb=yes` warhead can write its own bomb settings, which a bomb it plants follows in place of the rules' settings: [`IvanBomb.Delay`](/keys/ivanbomb.delay/), [`IvanBomb.Damage`](/keys/ivanbomb.damage/), [`IvanBomb.Warhead`](/keys/ivanbomb.warhead/), [`IvanBomb.AttachSound`](/keys/ivanbomb.attachsound/), [`IvanBomb.TickingSound`](/keys/ivanbomb.tickingsound/), [`IvanBomb.Image`](/keys/ivanbomb.image/) and [`IvanBomb.CanDetonateTimeBomb`](/keys/ivanbomb.candetonatetimebomb/). [`IvanBomb.Detachable`](/keys/ivanbomb.detachable/) decides whether a disarming weapon can remove the bomb, [`IvanBomb.DetonateOnSell`](/keys/ivanbomb.detonateonsell/) whether selling its structure sets it off, and [`IvanBomb.DestroysBridges`](/keys/ivanbomb.destroysbridges/) whether it destroys the bridge beside a bridge repair hut. A setting a weapon does not write keeps the rules' behavior.

## The countdown

The bomb goes off [`IvanTimedDelay`](/keys/ivantimeddelay/) frames after it is planted. [`BombAttachSound`](/keys/bombattachsound/) plays as it is planted, and [`BombTickingSound`](/keys/bombtickingsound/) ticks at the object until it goes off, whoever planted it. The bomb is silent while its object is off the map. Over an object carrying a bomb the player [can see](#seeing-and-disarming-bombs), the `BOMBCURS.SHP` icon counts down in six steps, flickering every [`IvanIconFlickerRate`](/keys/ivaniconflickerrate/) frames.

## Going off

The bomb does [`IvanDamage`](/keys/ivandamage/) through [`IvanWarhead`](/keys/ivanwarhead/) where the object stands, with the warhead's explosion, credited to the soldier that planted it. A bomb whose object is off the map when the time comes, such as inside a transport, waits and goes off as soon as the object is back on the map. A bomb on an object that is destroyed first goes off as the object dies, with the same damage and credit. A bomb on an object that leaves the game some other way goes with it. A structure that changes owner, by capture or mind control, loses its bomb unless soldiers can garrison it. In Ares rules it keeps the bomb, and a bomb on a vehicle that deploys or on a structure that packs up moves to what it becomes, with the time it has left.

## Ordering a bomb

When the player points an [`Ivan=yes`](/keys/ivan/) soldier at something it would attack, the cursor shows the bomb if the target's type is [`Bombable=yes`](/keys/bombable/) and the target carries no bomb yet. Otherwise it shows the no-move cursor, and clicking gives no order. A friendly transport is not a bomb target: over one with room the soldier shows the enter cursor and a click boards it, and over a full transport it shows the no-enter cursor. The key only limits the player's orders: a soldier that picks a target on its own still plants a bomb on an object whose type sets `Bombable=no`.

## Seeing and disarming bombs

The player sees a bomb that the player's house planted, and any bomb within [`BombSight`](/keys/bombsight/) cells of one of the player's objects.

When the player points an [`Engineer=yes`](/keys/engineer/#scope-infantrytype) soldier at an object carrying a bomb the player sees, the cursor shows the disarm cursor. The click orders the soldier to attack the object, so it needs a weapon whose warhead is [`BombDisarm=yes`](/keys/bombdisarm/). That warhead removes the bomb from what it hits instead of damaging it, and a weapon with it fires only at an object carrying a bomb. A soldier still attacking the object can bomb it again.

```ini title="rulesmd.ini"
[ENGINEER]
Primary=DefuseKit
BombSight=4

[DefuseKit]
Range=1.5
Warhead=BombDisarm
FireOnce=yes

[BombDisarm]
BombDisarm=yes
```

## Setting a bomb off early

With [`CanDetonateTimeBomb=yes`](/keys/candetonatetimebomb/), the player sets a bomb off at once by selecting only the vehicle or soldier carrying it and clicking it; the cursor shows the demolition cursor. Only the house that planted the bomb can do this, so the player first has to bomb one of their own units. Yuri's Revenge ships with `CanDetonateTimeBomb=no`.

## Death bombs

Yuri's Revenge plants only time bombs. A weapon with [`IvanBomb.DeathBomb=yes`](/keys/ivanbomb.deathbomb/) plants a death bomb on an enemy object instead, and one with [`IvanBomb.DeathBombOnAllies=yes`](/keys/ivanbomb.deathbombonallies/) on the planter's own and allied objects. A death bomb has no countdown: it goes off only when its object is destroyed, with the damage and credit of a time bomb, or when it is [set off by hand](#setting-a-bomb-off-early), which [`CanDetonateDeathBomb`](/keys/candetonatedeathbomb/) and the weapon's [`IvanBomb.CanDetonateDeathBomb`](/keys/ivanbomb.candetonatedeathbomb/) allow in place of the time bomb keys. Its icon shows the frame after the countdown frames, the thirteenth frame of `BOMBCURS.SHP`, all the time; an icon file with only whole pairs of frames shows nothing for it. Selling, capture and disarming treat it as they treat a time bomb, and the ticking sound plays as for a time bomb.
