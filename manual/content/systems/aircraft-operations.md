---
title: Aircraft operations
summary: "How aircraft choose and recheck landing zones, finish moves, unload cargo, make attack passes and accept attack orders."
category: units-movement
keys: []
related:
  - type: system
    id: repair
---

An aircraft's destination cell is its landing zone. While the aircraft flies there, the cell counts as reserved even though nothing stands in it yet.

## Landing-zone conflicts

Aircraft test a landing zone at two points: when they choose it, and repeatedly while they approach it. The approach check is the narrower of the two.

### Choosing a landing zone

Before an aircraft carries out a move, patrol or carryall order, it tests the cell it was sent to. If that cell fails, the aircraft searches outward from it and flies to the first cell that passes. If no cell passes, it keeps the original destination. An aircraft whose team is leaving the map skips the test.

A cell passes when **all of**:

- It lies inside the playable area.
- Nothing stands in it: no infantry, vehicle, aircraft, structure or terrain object.
- Tracked vehicles could drive into it.
- No other aircraft has it as its destination, whichever house that aircraft belongs to.
- It passes the approach check below.

A cell holding the aircraft itself, or an object the aircraft is in radio contact with such as the helipad it is docking at, skips the occupant, tracked-vehicle and destination checks. It must still lie inside the playable area and pass the approach check. A spawned aircraft may also land on a cell holding a spawner or another spawned aircraft. Its own spawner never keeps it from landing, even when the spawner hovers over the cell.

### Checking during the approach

A move or patrol order for any aircraft other than a carryall keeps testing the landing zone while the aircraft flies to it. A move order stops testing once the aircraft is over the cell. When the test fails, the aircraft chooses a landing zone again as described above. Cells outside the playable area never fail it.

The approach check fails when **any of**:

- Infantry, a vehicle or another aircraft is in the cell, whichever house owns it. While choosing, a carryall ignores the vehicle it has come to collect.
- Another aircraft is heading for the cell, and either both aircraft belong to the same house or each house considers the other allied.

A hostile aircraft heading for the cell does not interrupt a move or patrol approach, and neither does one whose house is allied in one direction only. Either one still keeps the cell from being chosen, because choosing counts every aircraft's destination.

A carryall flying to a cell rechecks it against the choosing conditions, without the approach check. Any aircraft heading for that cell, hostile or not, makes the carryall choose a landing zone again.

An attacking aircraft uses the same check when it picks a cell to fire from. There it also counts itself, so it never picks the cell it is in or the cell it is already heading for.

## Completing a normal move

A move order ends only when the aircraft has stopped moving. Entering the destination cell while still in motion does not end it, but from then on the aircraft keeps to that cell and no longer looks for another landing zone. Carryalls use a separate move sequence, so this does not apply to them.

## Unloading cargo

A loaded aircraft cannot unload while its cell holds a building. This applies to every building, including a helipad or repair facility. Over such a cell, the deploy cursor on the aircraft becomes a no-deploy cursor, and the unload order cannot be given.

The aircraft checks again when it lands to unload and before each passenger leaves. If a building is in its cell at that point:

- An aircraft belonging to a human player drops the unload order and switches to guard.
- A computer player's aircraft takes off and looks for another landing zone.

An aircraft carrying passengers lets them out one at a time, each into a free neighboring cell. If no neighboring cell can take the next passenger, that passenger stays aboard and is the next one the aircraft tries to place. Carryalls set their vehicle down by a different route.

## Attack passes

An aircraft attacks in one of three styles, chosen by its primary weapon and its type.

| Style | Applies when | What the aircraft does |
| --- | --- | --- |
| Strafing run | The weapon's projectile has no guidance (`ROT=1` or less) and is visible | Flies straight at the target and fires the weapon's [`Strafing.Shots`](/keys/strafing.shots/) in a row, five by default; the pass uses one point of [`Ammo`](/keys/ammo/) |
| Fighter pass | The projectile is guided and the type sets [`Fighter=yes`](/keys/fighter/) | Heads for a firing position, fires as soon as it is in range, at any heading, flies on without turning for the weapon's `ROF` delay, then picks its next position or returns to land |
| Hover attack | The projectile is guided and the type is not a fighter | Flies to a firing position, stops, turns to face the target and fires from a hover |

A hover attack and a fighter pass both start from a firing position chosen on a ring around the target, inside the weapon's range, at one of the two positions nearest the aircraft. Against a moving target, the two positions nearest where the target is heading are used instead.

An aircraft that is not a fighter also has to be turned to within about 11 degrees of its target before it fires. Every other reason an aircraft cannot fire, such as reloading or a target out of range, is judged first, so it takes precedence over a wrong heading.

An aircraft drops a target that is in the air. In a mod that declares armor types under `[ArmorTypes]`, as an Ares mod does, it keeps such a target, and flies after it, when the projectile of its primary weapon is [`AA=yes`](/keys/aa/).

## Landing at a structure

An aircraft that has gone idle in the air looks for a structure to dock at before it considers landing in the open. This applies when its type lists [`Dock`](/keys/dock/) buildings, and it has no enter order under way. A team member that has not entered the map yet is left alone. A move order does not stop the search, so an aircraft with `Dock` buildings that finishes a move heads for a free bay instead of landing where the move ended.

With [`AirportBound=yes`](/keys/airportbound/) the aircraft lands only over the structure it is in radio contact with. When it has none to dock at, it crashes.

## Issuing attack orders without ammunition

A player cannot order a grounded aircraft with an empty [`Ammo`](/keys/ammo/) pool to attack a unit or structure, or to guard an area. This holds whether or not the aircraft is docked at a helipad or other reload building.

An attack aimed at the ground is still accepted. That covers force-fire at a cell, and a click on an enemy wall its weapon can destroy, a destroyable cliff or a veinhole monster.

An airborne aircraft is not refused on ammunition grounds, and neither is a grounded one holding at least one round. Their attack orders follow the usual rules: the aircraft must be under the player's control, have a primary weapon, and not be stunned by an [EMP](/systems/emp-pulse/).
