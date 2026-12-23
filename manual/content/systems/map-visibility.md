---
title: Shroud, fog and the radar map
summary: "How the shroud and the fog of war hide terrain from each house, and how the radar map draws through them."
category: maps-scenarios
keys:
  - AircraftFogReveal
  - AllowShroudedSubteranneanMoves
  - AllyReveal
  - SpySat
  - SpySatActivationSound
  - SpySatDeactivationSound
  - GapGenerator
  - GapRadiusInCells
  - SuperGapRadiusInCells
  - AttackingAircraftSightRange
  - FlashFrameTime
  - FogRate
  - LeptonsPerSightIncrease
  - LocalSize
  - MoveToShroud
  - RadarCombatFlashTime
  - RadarOff
  - RadarOn
  - RevealByHeight
  - RevealTriggerRadius
  - ShroudGrow
  - ShroudRate
  - Sight
  - Size
  - VeteranSight
related:
  - type: system
    id: power
  - type: system
    id: cloaking
  - type: system
    id: ion-storms
  - type: system
    id: veterancy
  - type: system
    id: crates
  - type: enum
    id: RadarEventType
  - type: action
    id: TACTION_REVEAL_ALL
  - type: action
    id: TACTION_REVEAL_SOME
  - type: action
    id: TACTION_REVEAL_ZONE
  - type: action
    id: TACTION_CREEP_SHADOW
  - type: action
    id: TACTION_RESHROUD
  - type: mission
    id: TMISSION_REVEAL
  - type: mission
    id: TMISSION_RESHROUD
  - type: mission
    id: TMISSION_GOTO_SHROUD
  - type: command
    id: ToggleRadar
  - type: command
    id: CenterOnRadarEvent
---

Two covers hide terrain: the shroud and the fog of war. Every scenario starts fully shrouded. The fog starts off and is switched on by the game options or, in a campaign, by the map. Each house has its own shroud and fog. The tactical view and the radar show the local player's.

On this page, a human player is the house the player plays in a campaign, and any house a person plays outside a campaign, observers included. In a campaign, the player-controlled houses are the player's house and every other house the scenario marks [`PlayerControl=yes`](/keys/playercontrol/); only the player's house among them is a human player.

The `rules.ini` settings below affect shroud, fog and the radar. The values are examples; each key page gives the default.

```ini title="rules.ini"
[General]
AircraftFogReveal=4             ; fog radius, in cells, of an airborne aircraft with Sight=0
AllowShroudedSubteranneanMoves=no
AttackingAircraftSightRange=8   ; cells a human player's aircraft reveals when it fires near shroud
LeptonsPerSightIncrease=25      ; leptons of height per 10 percent of extra sight
RevealByHeight=yes
RevealTriggerRadius=7           ; cells the Reveal around waypoint action uncovers
VeteranSight=.5                 ; a SIGHT veteran's sight range is multiplied by this
FlashFrameTime=4                ; frames between flashes of a damaged object's radar blip
RadarCombatFlashTime=30         ; frames a damaged object's radar blip keeps flashing

[AudioVisual]
AllyReveal=yes
ShroudGrow=yes
ShroudRate=6                    ; game minutes between shroud regrowth passes
FogRate=.1                      ; game minutes between fog regrowth passes
```

## Whose looks count

A look is the scan an object makes of the cells around it. It uncovers each cell it reaches. The object making it is the looker.

A look uncovers cells for the looker's house and, while [`AllyReveal=yes`](/keys/allyreveal/), for every house that the looker's house counts as an ally. Those houses share its view.

A house with a limpet drone attached to the looker also gets the look, as if one of its own objects had made it. So does a house whose spy entered a [`SpyEffect.RevealRadar=yes`](/keys/spyeffect.revealradar/) structure of the looker's owner, when the looker is a vehicle, infantryman or aircraft.

A computer house has its own shroud and fog but ignores them when it chooses targets. The [Goto nearby shroud](/mapping/missions/tmission-goto-shroud/) team mission sends a team toward cells that are shrouded for the team's own house.

## Cell state

Each cell tracks the shroud and the fog separately, for every house. For each cover, a cell can be:

- **mapped**, when some part of it is uncovered but a partial piece of the cover may still be drawn over it;
- **clear**, when no part of that cover remains over it.

The partial piece drawn over a mapped cell depends on which of its eight neighbors are still unmapped. Some combinations have no matching artwork, so uncovering one cell also uncovers any neighbor that would need such a piece. One reveal can therefore open several cells.

Every map starts fully dark. Reading a scenario's `[Map]` [`Size`](/keys/size/), which declares the playfield, resets every cell to shrouded and fogged. No setting opens a scenario uncovered. A scenario that starts with the map revealed does it with a trigger.

### Which cell a coordinate is tested against

A raised coordinate is tested against the cell it is drawn over, not the cell it stands on. Every two height levels move the tested cell one step up the screen. At an odd height the coordinate lies between two cells, and it counts as uncovered if either of them is uncovered.

The reverse also applies. When a cell is uncovered for a human player, objects standing on high ground that is drawn over it are [discovered](#what-the-other-houses-know) by that player too. The game checks the cells below it on screen, one step at a time:

- the cell itself, if its ground is at most one level high;
- the next cell down the screen, if its ground is one to three levels high;
- the cell after that, if its ground is three to five levels high, and so on.

Fogging a cell walks the same cells and records the structures standing on them.

## Revealing terrain

### Sight range

[`Sight=`](/keys/sight/) counts cells, unlike a weapon's [`Range=`](/keys/range/), which is in leptons. An ordinary look lifts both the shroud and the fog from the cells it reaches. A vehicle, infantryman or structure with `Sight=0` makes no look at all. Only an aircraft does anything with a zero sight range, as [Who looks, and when](#who-looks-and-when) describes.

For vehicles, infantry and structures, two bonuses raise the range, in this order:

1. **Height.** Sight grows by 10 percent for each whole [`LeptonsPerSightIncrease`](/keys/leptonspersightincrease/) leptons of height. Height is measured from the map's lowest level, so standing on a hill counts. One height level is 104 leptons. With the engine default of 50, each level adds two steps: an object one level up sees 20 percent further, and one four levels up sees 80 percent further.
2. **Veterancy.** An object with the `SIGHT` [veteran ability](/systems/veterancy/#abilities) then multiplies that range by [`VeteranSight`](/keys/veteransight/).

Each step rounds the range down to a whole number of cells. Aircraft get neither bonus.

:::caution[Sight range is capped at ten cells]
A look reaches at most ten cells, whatever `Sight=`, the height bonus and the veteran bonus produce. Any range above ten has no further effect.
:::

:::danger[Keep LeptonsPerSightIncrease above zero]
`LeptonsPerSightIncrease=0` crashes the game with a division by zero on the next look by a vehicle, infantryman or structure.
:::

### The scan

A look is centered on the cell the looker is drawn over, not the cell it occupies. The center moves one cell back on each axis for every 30 pixels of height, which is one cell up the screen. A looker four levels up is centered two cells up the screen from its own cell. If that cell lies outside the playfield, the look reveals nothing. Otherwise it covers a disc: every playfield cell whose ring distance from the center is within the sight range. The ring distance is the longer of the cell's two offsets plus half the shorter, rounded down. A diagonal neighbor is at distance 1, a cell two across and one along is at distance 2, and a cell three across and three along is at distance 4. The test uses the playfield, not the smaller playable area, so a look can reveal cells in the map border. An object that has not entered the playable area takes no look at all. When the local area widens, an object that becomes part of it takes a fresh look only if its house is player-controlled.

With [`RevealByHeight=yes`](/keys/revealbyheight/), high ground can block a cell in the disc. For each cell, the game checks the ground height of one probe cell. The cell is revealed only if the probe's ground is no more than three height levels above the looker. To find the probe, take the cell's position relative to the cell the looker stands on, move two cells down the screen, then one cell toward the looker.

Only that probe is checked. Ground between the looker and the cell is not examined, and no setting changes the three-level limit.

With `RevealByHeight=no`, a vehicle or infantryman that has moved one cell rescans only the outer three rings of its disc. With `RevealByHeight=yes`, every look scans the whole disc.

### Who looks, and when

A vehicle, infantryman or structure can look only after it has been inside the playable area, the region [`LocalSize`](/keys/localsize/) declares inside the playfield. It qualifies when it is placed there or reaches the center of a cell there, and it keeps qualifying when it moves out. It loses the qualification if it is placed outside the playable area, for example by leaving a transport there. When the playable area changes, the game rechecks every object against the cell it stands on, so an object the new area leaves outside also loses it.

The vehicles, infantry and structures of a house with [`MultiplayPassive=yes`](/keys/multiplaypassive/) never look, in a campaign or outside one.

Regular looks happen as follows:

- A vehicle or infantryman looks each time it reaches the center of a cell.
- An infantryman looks once a second while it is moving in the air, if its `Sight=` is above zero.
- An aircraft or a vehicle in the air looks every 15 frames while it is moving and its owner is a human player or an ally of one. Yuri's Revenge asks about the local player only; asking about every human player keeps the shroud the same on every machine of a network game. An aircraft's look skips the playable-area test, the height bonus and the veteran bonus. A vehicle's look keeps them.

A landed aircraft sees one cell, whatever its `Sight=`.

An airborne aircraft whose type sets `Sight=0` lifts only the fog, within [`AircraftFogReveal`](/keys/aircraftfogreveal/) cells, and only while fog of war is on. Its look every 15 frames needs the same moving, allied owner as the regular look above. This fog-only look works only on cells already out of the shroud. It applies the height test only while the aircraft flies below half the `[General]` [`FlightLevel`](/keys/flightlevel/#scope-global-rules), the rules-wide value, not the aircraft type's key of that name.

An object also looks at once when:

- it is a vehicle, infantryman or aircraft, and it is placed on the map, for example when it leaves a structure or a transport; in a campaign, only the player's own objects look then;
- an aircraft transport sets it down;
- it finishes a teleport, surfaces from a tunnel, or lands from a jumpjet flight;
- it arrives by drop pod;
- it is a structure, and it is captured;
- it is a vehicle, infantryman or aircraft, and the playable area grows to include it; in a campaign, only a player-controlled house's objects look then;
- a human player [discovers](#what-the-other-houses-know) it.

In a campaign, only the player's own objects make the discovery look. Outside a campaign, an object looks each time a human player discovers it. The discovery look is an ordinary look: it uncovers ground for the object's owner and the houses that share the owner's view, and the player who discovered the object gains nothing from it without that view. Outside a campaign, every human player discovers each object as it is placed, so a structure an ally places uncovers the ground around it at once while `AllyReveal=yes`, unless its country sets [`MultiplayPassive=yes`](/keys/multiplaypassive/).

Terrain objects and animations never look. Only vehicles, infantry, aircraft and structures do.

Several other events reveal ground.

When an object fires at an object that a human player owns, it reveals the ground within three cells of itself to that player if either of these holds, unless the weapon is [`RevealOnFire=no`](/keys/revealonfire/):

- the firer belongs to another house, and that player has not discovered it;
- the firer stands on ground that is shrouded or fogged for that player, and it is not one of that player's aircraft.

A human player's aircraft that fires reveals [`AttackingAircraftSightRange`](/keys/attackingaircraftsightrange/) cells around itself to its owner if the owner's shroud covers the target, the aircraft's own position, or any of three points two cells diagonally from the aircraft.

Both firing reveals uncover ground for the house they are made for and for the houses that share its view. In a campaign, both reveals also apply to the other player-controlled houses, and their tests read the player's own shroud, fog and discoveries.

When a house makes another its ally while `AllyReveal=yes`, every object of the house that made the alliance looks at once, so the new ally sees what those objects see. The objects of a [passive house](/keys/multiplaypassive/) never look, so its alliances reveal nothing.

A spy that enters a [`Radar=yes`](/keys/radar/) structure shrouds the map again for the structure's owner, as [Infiltrating it](/systems/capture/#infiltrating-it) describes.

Placing a [`RevealToAll=yes`](/keys/revealtoall/) structure reveals the ground around it, out to its `Sight`, to every human player other than its owner.

### Reveals granted outright

These trigger actions and this team mission reveal ground for every human player:

- [Reveal around waypoint...](/mapping/actions/taction-reveal-some/) reveals [`RevealTriggerRadius`](/keys/revealtriggerradius/) cells around a waypoint, with the height test.
- [Reveal zone of waypoint...](/mapping/actions/taction-reveal-zone/) reveals two cells around every playable-area cell that shares the waypoint's crusher [movement zone](/glossary/#movement-zone), with the height test.
- [Reveal all map](/mapping/actions/taction-reveal-all/) lifts both covers from every cell of the playfield.
- [Reveal map](/mapping/missions/tmission-reveal/) lifts the shroud only and leaves the fog.

A working [`SpySat=yes`](/keys/spysat/) structure lifts the shroud from every cell for its owner, as Reveal map does. [The spy satellite](#the-spy-satellite) describes when the structure counts and what happens when the owner loses it.

An observer's seat, and a house's defeat outside coach mode, lift both covers from every cell for that house. [Observers and coach mode](/systems/observers/) covers that view. Under coach mode, defeat changes nothing.

The reveal and darkness crate results act for the player who controls the collecting house, as [crates](/systems/crates/#results-that-reach-the-whole-map) describes.

Reveal all map, Reveal map and the reveal crate mark each house they reveal the map to as fully revealed. After that, the four reveals listed above and the reveal crate do nothing more for that house; only an observer's seat or defeat still reveals everything. Reveal all map therefore cannot lift the fog that Reveal map or the reveal crate left.

### The spy satellite

A house's [`SpySat=yes`](/keys/spysat/) structure counts while it stands on the map, is [operational](/systems/power/#defenses), and is not being sold. In a campaign, a player-controlled house's structure counts only once the player has discovered it. The house checks whenever its power or its structures change.

When the first such structure starts counting, the shroud lifts from every cell for the house, and the local player hears [`SpySatActivationSound`](/keys/spysatactivationsound/). The reveal marks the house as fully revealed, as Reveal map does.

When the last one stops counting, every cell goes back under the shroud and the fog for that house, and its objects look again, so only ground they see stays uncovered. The local player hears [`SpySatDeactivationSound`](/keys/spysatdeactivationsound/). Ground uncovered by earlier reveals is lost too, and the house is no longer marked as fully revealed.

### Gap generators

A [`GapGenerator=yes`](/keys/gapgenerator/) structure shrouds the ground around it while it works for each human player who is still in the game and is neither its owner nor an ally of its owner. Which players it shrouds is settled when it starts working. Computer houses are not affected. The owner and the owner's allies see the ground as before, and their radar shows it at half brightness.

```ini title="rulesmd.ini"
[MYGAP] ; example BuildingType
GapGenerator=yes
GapRadiusInCells=10
Powered=yes
```

The structure works while it stands on the map, is [operational](/systems/power/#defenses), and has finished its buildup. Its gap covers every cell within [`GapRadiusInCells`](/keys/gapradiusincells/) cells of the cell it is drawn over. When it starts working, those cells go under the shroud and the fog, except the ones a shrouded player has in sight. Each shrouded player also loses the fully-revealed mark, so a later reveal works again.

A shrouded player can look into the gap, but only for as long as something keeps the ground in sight:

- A vehicle, infantryman or structure whose [look](#whose-looks-count) counts for the player uncovers the cells it sees and keeps them open while it stays. That includes the objects of an ally under [`AllyReveal=yes`](/keys/allyreveal/), and another player's [`RevealToAll=yes`](/keys/revealtoall/) structure.
- Every 120 frames, the cells in the gap that nothing keeps in sight go back under the shroud and the fog.
- An aircraft uncovers cells but does not keep them open. The same holds for an enemy that is revealed because it fires, an attacking aircraft's reveal, a super weapon's, and the trigger actions Reveal around waypoint and Reveal zone of waypoint. Those cells close at the next pass.
- Whatever reveals the whole map, such as a [spy satellite](#the-spy-satellite), the reveal crate or Reveal all map, also ends the gaps in place for that player. They hold again once the player's map is shrouded, by the loss of the satellite for example. A gap that starts working after the reveal shrouds the player again, spy satellite or not.

When the structure stops working because it is sold, destroyed, captured or loses power, the cells that nothing has in sight stay covered until something uncovers them, and what is uncovered then stays open. A shrouded player's working spy satellite uncovers them at once. Cells that another working gap covers stay under that gap. A captured gap generator starts working for its new owner on its next update.

The owner can also charge the structure by clicking it, if its type has [`SuperGapRadiusInCells`](/keys/supergapradiusincells/). The gap then covers that many cells until the owner discharges it by clicking again or the structure loses power. The change happens at once: the old gap is lifted and the new one put in place.

## The fog of war

Whether fog is on depends on the game type:

- In a campaign, fog starts off, and only the map's [`FogOfWar=yes`](/keys/fogofwar/) turns it on.
- In a skirmish or network game, the game options decide, and the map's setting is ignored.

When fog is on, the end of scenario loading fogs every cell the local player has not yet uncovered. While fog is on, the shroud is drawn with the fog artwork, so both covers look the same.

A cell that goes under the fog records what stands on it. A structure whose whole footprint is fogged leaves a stand-in on each footprint cell, and the player keeps seeing the structure as it was. A vehicle, infantryman or aircraft leaves no stand-in and is deselected, so it disappears from view. Lifting the fog discards the stand-ins, removing a multi-cell stand-in from every cell it covered.

Looks and most reveals lift the shroud and the fog together. The [Reveal map](/mapping/missions/tmission-reveal/) team mission and the reveal crate lift the shroud alone. A fog-only reveal works only on cells already out of the shroud.

Nothing is fogged for an observer or for a defeated player outside coach mode, and the fog is not drawn for them.

## Losing ground again

Two regrowth passes cover ground again, one for the shroud and one for the fog. Each covers ground for every house except the house of an observer and a house defeated outside coach mode, which keep [the whole map](/systems/observers/#the-whole-map).

Both passes leave uncovered the ground that watching objects can still see. Outside a campaign, every vehicle, infantryman and structure on the ground is a watching object, except those of a house with [`MultiplayPassive=yes`](/keys/multiplaypassive/). Each one keeps ground uncovered for its owner and for the houses that share the owner's view. Aircraft in flight do not watch.

In a campaign, the watching objects are:

- the objects on the ground of player-controlled houses that the player has discovered;
- while `AllyReveal=yes`, the structures of computer houses allied to the player, except those of a house with [`MultiplayPassive=yes`](/keys/multiplaypassive/).

An allied computer house's vehicles and infantry are not watching objects in a campaign. They uncover ground only when they move, so a mission can keep the ground around them hidden until the player reaches it.

### Shroud regrowth

While [`ShroudGrow=yes`](/keys/shroudgrow/) and [`ShroudRate`](/keys/shroudrate/) is not zero, a shroud pass runs every `ShroudRate` game minutes. The first pass runs as soon as both conditions hold; the interval only spaces the passes after it.

Each pass shrouds the edge of every uncovered area: the cells that are mapped but still show a partial shroud piece. Cells deeper inside an uncovered area are clear, so the pass never touches them. The shroud therefore creeps inward one cell per pass and never reappears in the middle of an uncovered area. The watching objects then look again and uncover whatever they can still see.

[Creep shadow back in](/mapping/actions/taction-creep-shadow/) runs one shroud pass on demand, whatever `ShroudGrow` and `ShroudRate` say.

### Fog regrowth

While fog of war is on and [`FogRate`](/keys/fograte/) is not zero, a fog pass runs every `FogRate` game minutes. The first pass runs as soon as both conditions hold.

Each pass works on the edge of the fog the way the shroud pass works on the edge of the shroud. It fogs the edge cells that no watching object can see, so the fog also creeps inward one cell per pass. The watching objects only keep their cells clear; they do not uncover new ground.

The exception is a structure of an allied computer house in a campaign while `AllyReveal=yes`, unless its country sets [`MultiplayPassive=yes`](/keys/multiplaypassive/). Its look during the pass is an ordinary one, so each fog pass lifts both covers around it.

### Re-shrouding everything

[Reshroud map](/mapping/actions/taction-reshroud/) and its [team mission](/mapping/missions/tmission-reshroud/) return every cell to shrouded and fogged for every human player, and clear each such player's fully-revealed mark so the reveal actions work for them again. An observer, and a player defeated outside coach mode, keep [the whole map](/systems/observers/#the-whole-map). The watching objects then look again and uncover what they can still see.

## The radar map

### What it draws

The radar's background is a picture of every cell in the playable area. Each cell takes the first color that applies:

1. a fixed light tan for a terrain object on the cell, whatever its artwork or RadarColor says;
2. the bridge color, for a cell under a bridge;
3. the radar color of an overlay that is not Tiberium;
4. the color of the Tiberium growing there;
5. otherwise, the tile's low color, scaled by the theater's [`LowRadarBrightness`](/keys/lowradarbrightness/) and halved. Both halves of the cell take that color, whatever its height. A cell with no tile record draws gray.

Objects appear as blips over that picture, in the owning house's color. Disguised infantry use the local player's color instead. In a cell under the local player's shroud, only an object whose house the local player controls draws a blip; the other objects there leave the pixel black.

Where several objects share one radar pixel, only one blip is drawn, and the local player's objects take priority. An object in [limbo](/glossary/#limbo) has no blip. A structure's pixels that fall outside the radar are not drawn; a vehicle, infantryman or aircraft there is drawn on the nearest edge pixel instead. Which other objects appear at all is decided by the radar test in [cloaking and detection](/systems/cloaking/#on-the-radar).

Damage that has any effect makes the damaged object's blip flash for [`RadarCombatFlashTime`](/keys/radarcombatflashtime/) frames. Only the local player's objects flash. The blip switches between its normal and inverted color every [`FlashFrameTime`](/keys/flashframetime/) frames.

A white rectangle marks the part of the map the tactical view is showing, and a white frame surrounds the pane. Radar events are drawn over the terrain and the blips; [radar event](/reference/enums/radar-event/) covers the kinds and their timings.

### What it refuses to draw

:::caution[The radar hides terrain only under the shroud]
The background picture ignores the shroud, the fog and ownership. It holds the true color of every playable-area cell at all times. As each pixel is drawn, the game checks whether the ground under it is shrouded and draws black if it is. That check is the only thing that hides terrain on the radar.
:::

Fog does not hide terrain on the radar. Fogged ground keeps its true color there, even while the tactical view hides it. Only objects drop off the radar under fog.

While the pane is opening or closing, only the frame animation is drawn: 32 frames, four system ticks each. [`RadarOn`](/keys/radaron/) plays as the pane starts to open, and [`RadarOff`](/keys/radaroff/) as it starts to close. Clicks on the pane do nothing unless it is fully open and showing the map.

Whether the pane is raised at all is decided elsewhere. [Power output and drain](/systems/power/#radar) covers the availability test, and [ion storms](/systems/ion-storms/#radar) the suppression that overrides it.

## What the other houses know

Discovery is recorded on each object, separately for each house. Every machine in a network game records the same marks.

Only human players discover other houses' objects. Outside a campaign, every human player discovers every object as soon as it is placed on the map. In a campaign, the player discovers an object as it is placed if its cell is free of both the shroud and the fog; a structure is also discovered if its cell is completely clear of shroud. In both, an object placed outside the playable area, and an infantryman whose type has `Sight=0`, start undiscovered by every human player.

After placement, a human player discovers an object when either of these happens:

- the cell the object is drawn over is uncovered for that player;
- the object reaches the center of a cell that is completely clear of that player's shroud.

In a campaign, the player also discovers any object as soon as its position is no longer shrouded, even under fog. An object discovered this way does not spring Discovered by player and does not look, so the event can be missed for it.

A computer house discovers only its own objects, as they are placed. Every house also discovers a structure it builds as soon as it places it.

The first time a human player other than the owner discovers an object:

- the object's tag springs the [Discovered by player](/mapping/events/tevent-discovered/) event;
- the owner's house counts as discovered for [House Discovered...](/mapping/events/tevent-house-discovered/);
- a computer house's object on an Ambush mission switches to Hunt.

None of these happens again until the human players' marks on the object are cleared. That happens when the object goes into [limbo](/glossary/#limbo), for example by boarding a transport, unless it belongs to a human player or, in a campaign, to any player-controlled house. Computer houses keep their marks. A discovered object can also look, as [Who looks, and when](#who-looks-and-when) describes.

Also in a campaign, the objects of every player-controlled house do not automatically target an object of another house that the player has not discovered, unless that object is an aircraft.

The shroud also limits orders. An order onto a shrouded cell is refused unless the object's type has [`MoveToShroud=yes`](/keys/movetoshroud/) and the cell lies inside the playable area. An allowed order becomes a plain move, except a patrol waypoint order. In a campaign, an order onto a shrouded object also becomes a plain move for a `MoveToShroud=yes` type and is refused for any other.

A subterranean unit ordered to move onto a shrouded object does nothing unless [`AllowShroudedSubteranneanMoves=yes`](/keys/allowshroudedsubteranneanmoves/). An aircraft ignores that order regardless.

:::note[Gap generators are the only way to hide ground from an opponent]
There is no GPS reveal or radar jamming. Apart from [gap generators](#gap-generators), no structure, weapon or setting lets one house hide uncovered ground from another. A [`Camera=yes`](/keys/camera/) weapon does not reveal ground either.

A stun can still take a player's radar away. An [EM pulse](/systems/emp-pulse/) stuns every building inside its radius, whoever owns it, and a stunned [`Radar=yes`](/keys/radar/) structure stops supplying the radar map for as long as the stun lasts. [Power output and drain](/systems/power/#radar) covers that test.
:::

## Parsed settings without effect

[`BlendedFog`](/keys/blendedfog/) and [`CameraRange`](/keys/camerarange/) are read but change nothing; their pages explain why.
