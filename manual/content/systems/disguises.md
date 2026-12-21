---
title: Disguises
summary: "How a spy takes on another soldier's look, and who sees through it."
category: combat-targeting
keys:
  - MakesDisguise
  - CanDisguise
  - Disguised
  - FireOnce
  - PermaDisguise
  - AlliedDisguise
  - SovietDisguise
  - ThirdDisguise
  - DisguiseWhenStill
  - DefaultMirageDisguises
  - DisguiseFakeBlinkTime
  - DisabledDisguiseDetectionPercent
  - InfantryBlinkDisguiseTime
  - DetectDisguise
  - DetectDisguiseRange
related:
  - type: system
    id: capture
---

An object of a [`CanDisguise=yes`](/keys/candisguise/) type that hits a soldier with a [`MakesDisguise=yes`](/keys/makesdisguise/) warhead takes on that soldier's look: its type's artwork and name, in its house's colors. If that soldier is itself disguised, the object takes on the look the soldier shows instead, so a spy that copies a spy wears the default soldier of the other spy's side. A weapon with `Range=-2` reaches any target, so a spy can copy a soldier anywhere on the map.

```ini title="rulesmd.ini"
[MYSPY] ; example InfantryType
Primary=MyMakeupKit
CanDisguise=yes

[MyMakeupKit]
Range=-2       ; reaches any target
FireOnce=yes   ; one shot, then the spy drops the target
Warhead=MySnapshot

[MySnapshot]
MakesDisguise=yes
```

The disguise shows only to players whose house is not an ally of the disguised object's owner; its owner and allies see it as it is. It lasts until the object copies another soldier, until a hit hurts it or a [`RemoveDisguise=yes`](/keys/removedisguise/) warhead strikes it, or until the house it imitates leaves the game. The warhead does no damage, whether or not it disguises anything.

A `CanDisguise=yes` type with [`PermaDisguise=yes`](/keys/permadisguise/) is disguised from the start and never loses its disguise to damage. Only a `RemoveDisguise=yes` warhead takes it away, and then it does not come back. Whenever it has no other disguise, it looks like its owner's side's default soldier: the side's own [`DefaultDisguise`](/keys/defaultdisguise/) when its section sets one, otherwise [`AlliedDisguise`](/keys/allieddisguise/), [`SovietDisguise`](/keys/sovietdisguise/) or [`ThirdDisguise`](/keys/thirddisguise/), in its owner's colors.

An infantry type with [`Disguised=yes`](/keys/disguised/) is a separate, older disguise: it always looks like the rules' `Disguise` type to other houses.

A disguised soldier looks like a friend to a house when it wears that house's soldier, or an ally's soldier, and no [`DetectDisguise`](/keys/detectdisguise/) structure of that house covers its cell. The house's units then pass it over when they scan for targets, and do not fire back at it. A [`DetectDisguise=yes`](/keys/detectdisguise/) scanner sees through the disguise, and so does a computer house when [`AIDetectDisguise`](/keys/aidetectdisguise/) is set. A `PermaDisguise` soldier wears its owner's soldier, so the houses that are not its owner's allies attack it.

## Vehicles that hide as terrain

A [`DisguiseWhenStill=yes`](/keys/disguisewhenstill/) vehicle looks like a tree while it stands still: it picks one of the [`DefaultMirageDisguises`](/keys/defaultmiragedisguises/) terrain types at random. The type also needs `CanDisguise=yes` without `PermaDisguise=yes`; otherwise it never takes a look. A vehicle in radio contact with another object, such as one being mended on a service depot, takes no new look until the contact ends. It drops the disguise as soon as it moves. A hit that does damage drops it too, and the vehicle cannot take a new one for twice the damage in frames. On seven frames in eight, a soldier of a house that is not an ally standing in a neighboring cell also drops the disguise, and the vehicle cannot take a new one for [`InfantryBlinkDisguiseTime`](/keys/infantryblinkdisguisetime/) frames. While it looks like terrain, it is drawn without its vehicle shadow. A unit that the vehicle hits does not fire back while the vehicle is disguised to that unit's house, which means the house is not allied with the vehicle's house and no detector of that house covers the vehicle's cell.

Which look a viewer sees depends on whose vehicle it is and on the frame:

- The player's own vehicle looks like terrain in frames 8 to 55 of each 256-frame cycle, counted from the frame its terrain type was picked, and like a tank in the other frames. Detectors do not change this.
- Any other vehicle, such as a computer house's, looks like a tank to every viewer for [`DisguiseFakeBlinkTime`](/keys/disguisefakeblinktime/) frames after it fires.
- Otherwise, any other vehicle looks like terrain to every viewer, allies included, unless a detector of the viewer's house covers its cell. A viewer with such a detector sees the tank.

A computer house's units pick a Mirage tank as an automatic target only in those blink frames, and then only on a roll set by [`DisabledDisguiseDetectionPercent`](/keys/disableddisguisedetectionpercent/) for the house's difficulty. A human house's units never pick it automatically, and units of a type with [`DetectDisguise=yes`](/keys/detectdisguise/) see through the disguise. The player's own vehicle has a short translucent shimmer in bursts of its cycle, on either look. Other vehicles get no shimmer.

A vehicle that looks like terrain to its owner stays on the clickable list, so a click on it and a [type-select](/commands/typeselect/) tap still select it.

## Structures that see through disguises

A [`DetectDisguise=yes`](/keys/detectdisguise/) structure shows its owner the objects within [`DetectDisguiseRange`](/keys/detectdisguiserange/) cells as they are: an object that copied a soldier keeps its own look and name, and a still `DisguiseWhenStill` vehicle is drawn as a vehicle. The structure starts doing this when it is first [operational](/systems/power/#defenses) on the map, and losing power afterwards does not stop it. It stops when it leaves the map, and a working one that is captured works for its new owner instead.

```ini title="rulesmd.ini"
[MYSENSOR] ; example BuildingType
DetectDisguise=yes
DetectDisguiseRange=8
```

A soldier in a cell that such a structure covers does not look like a friend to its owner, so the owner's units can pick it as a target. The same cells show the soldier as it is on screen. [`DetectDisguise`](/keys/detectdisguise/) on any object also lets it pick a disguised soldier as a target, as its key page describes.
