---
title: Sidebar and build queue
summary: "Lists what the player can build on four tabs of cameos, or five in the modern interface, shows each order's progress on its cameo, and turns clicks into production orders."
category: interface-controls
keys:
  - BuildCat
  - Cameo
  - CameoPCX
  - CameoSortOrder
  - ConsideredAircraft
  - CreditTicks
  - LargeSidebarStrips
  - MaximumQueuedObjects
  - RecheckPrerequisites
  - ScoldSound
  - SidebarCameoText
  - SidebarSorting
  - SortCameoAsBaseDefense
  - SuperWeaponSidebar
  - SuperWeaponSidebar.Allow
  - SuperWeaponSidebar.AllowByDefault
  - SuperWeaponSidebar.BottomPCX
  - SuperWeaponSidebar.CameoHeight
  - SuperWeaponSidebar.CenterPCX
  - SuperWeaponSidebar.Interval
  - SuperWeaponSidebar.LeftOffset
  - SuperWeaponSidebar.Max
  - SuperWeaponSidebar.MaxColumns
  - SuperWeaponSidebar.OffPCX
  - SuperWeaponSidebar.OnPCX
  - SuperWeaponSidebar.PriorityHouses
  - SuperWeaponSidebar.Pyramid
  - SuperWeaponSidebar.RequiredHouses
  - SuperWeaponSidebar.TopPCX
  - SuperWeaponSidebarKeysEnabled
  - ToggleSuperWeaponSidebarKeyEnabled
  - ShowSidebarCounters
  - SupportPowersTab
  - PowerDelta.Show
  - PowerDelta.Force
  - PowerDelta.ConditionYellow
  - PowerDelta.ConditionRed
  - HarvesterCounter.Show
  - HarvesterCounter.Force
  - HarvesterCounter.Label
  - HarvesterCounter.ConditionYellow
  - HarvesterCounter.ConditionRed
  - UseCameoSortOrder
related:
  - type: system
    id: production
  - type: system
    id: power
  - type: system
    id: superweapons
  - type: system
    id: map-visibility
  - type: command
    id: ToggleRadar
---

The sidebar is the fixed-width panel along the right edge of the screen. From the top down it holds the credit readout, the diplomacy and options buttons, the radar pane, the repair and sell buttons, four tabs, and the cameos of the tab that is shown, two to a row. Each tab has its own strip of cameos, and clicking a tab shows its strip in place of the one shown before. Production on the other tabs goes on while they are hidden. A saved game keeps the shown tab. The panel stays up for the whole match. In the classic interface an observer gets the panel with every strip empty; in the modern one [a spectator view](/systems/observers/#the-modern-interface) takes its place.

## The tabs

Each tab's tooltip names it: Structures Tab, Armory Tab, Infantry Tab or Vehicles Tab. The modern interface's fifth tab is named Support Powers Tab.

A click on a cameo that the sidebar accepts plays [`GUIBuildSound`](/keys/guibuildsound/).

A tab with no cameos is disabled. A click on it does nothing, and its tooltip adds `(Disabled)` on a second line. A click on an enabled tab plays `GUITabSound`, including a click on the tab already shown.

The shown tab changes in two cases:

- The first cameo added to a panel with no cameos shows its tab.
- The strips are checked again, and a strip that held cameos is emptied. The shown tab then moves to the first tab, in order, that still holds cameos. This applies even when the emptied strip is not the shown one. [What removes a cameo](#what-removes-a-cameo) describes the check.

## The support powers tab

The modern interface can show a fifth tab, below the four others, with a lightning bolt in a ring. At a Sidebar rows setting of 1 or 2 the tabs stand in a row above the cameos instead of a column, so that all of them stay on the panel. It lists only superweapon cameos, which then leave the second tab. [`SupportPowersTab`](/keys/supportpowerstab/) decides whether it is there: the player's option is on by default, a mod's UIMD.INI can force it on or off, and the rules or a map can force it over UIMD.INI. The classic interface has four tabs, so its superweapons always stay on the second tab.

Changing the option, or loading a game saved under another setting, moves the cameos to the tab that holds them now, and the shown tab goes back to the second one when the fifth disappears. The tab flashes while a weapon on it is ready, shows the same charge clock and caption as the second tab, and is shown by the [`SupportPowersTab`](/commands/supportpowerstab/) command. The [superweapon sidebar](#the-superweapon-sidebar) lists the same weapons in either case.

## What the strips list

A cameo appears on a strip when one of the player's structures offers its type. A structure makes offers only while it is on the map, discovered by the player, switched on, and not being sold or queued to be sold.

Each such structure offers a whole category at once: every type in the list its [`Factory=`](/keys/factory/) names (`[BuildingTypes]`, `[VehicleTypes]`, `[InfantryTypes]` or `[AircraftTypes]`). A type reaches the strip only if [the house may build it](/systems/production/#what-a-house-may-build) and some structure the house owns could produce it. The build limit is the one exception: a type the house already owns as many of as a positive [`BuildLimit=`](/keys/buildlimit/) allows still reaches the strip, darkened. A type already on the strip is not added again.

Each type goes to one tab:

| Tab | What it lists |
| --- | --- |
| First | Structures, except those with [`BuildCat=Combat`](/keys/buildcat/) |
| Second | Structures with `BuildCat=Combat`, and [superweapon cameos](/systems/superweapons/#the-sidebar-cameo) |
| Third | Infantry |
| Fourth | Vehicles, ships and aircraft |
| Fifth | [Superweapon cameos](#the-support-powers-tab) when the modern interface has the support powers tab |

### The order of the strips

Each new cameo is inserted before the first cameo on its strip that it sorts ahead of, so a strip stays in the same order whatever order its cameos were added in. Two cameos are compared on each of the following in turn, and the first difference decides:

1. **[`CameoPriority=`](/keys/cameopriority/)**, highest first. A type or superweapon that does not set it has 0.
2. **Superweapons** come before every other type. Among superweapons, the shorter [`RechargeTime=`](/keys/rechargetime/) comes first.
3. **The player's side.** A type whose [`AIBasePlanningSide=`](/keys/aibaseplanningside/) is the player's side comes before one whose value is not.
4. **Ground, air, water**, on the vehicle strip: ground vehicles, then types with [`ConsideredAircraft=yes`](/keys/consideredaircraft/), then [`Naval=yes`](/keys/naval/) types. Every AircraftType counts as an aircraft unless it sets `ConsideredAircraft=no`.
5. **[`TechLevel=`](/keys/techlevel/#scope-aircrafttype)**, lowest first.
6. **Cost** to the player, after the country's cost modifiers, lowest first. Superweapons skip this and the three rules before it.
7. **Type ID**, only with [`SortCameoByName=yes`](/keys/sortcameobyname/): the section name, in character-code order.
8. **Name**, the name the player sees, in character-code order.

When two cameos tie on all of these, the one added later goes first.

[`UseCameoSortOrder=yes`](/keys/usecameosortorder/) replaces this order with one set by the rules alone. Entries are then compared on each of the following in turn, and no two entries can tie on all four:

1. **Kind.** Superweapons, then infantry, then aircraft, then vehicles, then structures. Only the second and fourth strips hold more than one kind.
2. **[`CameoSortOrder=`](/keys/cameosortorder/)**, lowest first.
3. **Group**, for structures only: ordinary buildings, then walls, then gates, then base defenses. A type that fits more than one group takes the first of them in this order.
   - A wall is a type with [`Wall=`](/keys/wall/#scope-buildingtype), [`FirestormWall=`](/keys/firestormwall/), [`LaserFence=`](/keys/laserfence/) or [`LaserFencePost=`](/keys/laserfencepost/).
   - A gate is a type with [`Gate=`](/keys/gate/).
   - A base defense is a type with [`SortCameoAsBaseDefense=`](/keys/sortcameoasbasedefense/). When that key is absent, it takes the type's [`IsBaseDefense=`](/keys/isbasedefense/#scope-buildingtype) value.
4. **Declaration order**, the type's place in `[BuildingTypes]`, `[VehicleTypes]`, `[InfantryTypes]`, `[AircraftTypes]` or `[SuperWeaponTypes]`.

Both keys that place a structure's cameo are written in its type section:

```ini title="rules.ini"
[SOMEBUILDING]              ; a BuildingType
CameoSortOrder=10           ; where this type's cameo sits among the structures
SortCameoAsBaseDefense=yes  ; group it with the base defenses
```

[`SidebarSorting=no`](/keys/sidebarsorting/) turns ordering off. Each new cameo then goes to the end of its strip, and types offered together by one structure keep their declaration order.

A strip is sorted again after a saved game is loaded, because the rules or the sorting setting may have changed since the save; cameos that tie keep their saved order. With `UseCameoSortOrder=yes`, a strip is also sorted again whenever a cameo is added to it. If the strip has been scrolled, the cameo on its top row stays on the top row. Sorting does not affect production in progress.

Adding a cameo plays the new-construction-options announcement. Superweapon cameos are added without it, and so is every cameo added while a scenario is still being set up.

Each strip holds up to 75 cameos and shows at most 60 at a time. [`LargeSidebarStrips=yes`](/keys/largesidebarstrips/) raises the capacity to 225. The arrows below the cameos scroll through the rest. A type offered to a full strip is left off it, whatever its place in the order.

### What removes a cameo

The strips are checked again after events that can change what the player may build, and a cameo is removed if its type fails the check. Of the five gates in [what a house may build](/systems/production/#what-a-house-may-build), it applies all five by default, as the check that added the cameo does. With [`RecheckPrerequisites=no`](/keys/recheckprerequisites/), it applies only the build limit, so it is looser than that check.

A cameo is removed when **Any of** these is true:

- No structure the player owns could produce the type. A structure counts when it meets **All of**:
  - it is on the map;
  - it is not being sold or queued to be sold;
  - its [`Factory=`](/keys/factory/) names the type's kind;
  - its [`Owner=`](/keys/owner/) overlaps the type's.
- The type's [`BuildLimit=`](/keys/buildlimit/) is zero or below and has been used up.
- With `RecheckPrerequisites=yes` (the default), the house may no longer build the type.

The factory test is [the factory search](/systems/production/#what-counts-as-a-factory) without its switched-on requirement; the construction-yard clause still applies. Switching off every factory of a category therefore darkens those cameos but does not remove them. The test fails once the house has no such structure left, for example after the last one is destroyed or captured.

A superweapon cameo is removed when no structure the house owns supplies that superweapon any more.

:::caution[With `RecheckPrerequisites=no`, a lost prerequisite leaves the cameo in place]
With `RecheckPrerequisites=no`, selling or losing a structure named in a type's [`Prerequisite=`](/keys/prerequisite/) does not remove, darken or disable that type's cameo. A click on it still starts production, because the check made when production starts also skips prerequisites. A house can keep building a type whose prerequisite is gone.

By default ([`RecheckPrerequisites=yes`](/keys/recheckprerequisites/)), the cameo is removed at the next check. Every copy of that type the factory holds, queued or in production, is canceled with it.
:::

When a cameo is removed, the rest of the strip closes up. The topmost cameo that was visible before the removal and is still on the strip stays on the row it occupied, as far as the strip's length allows. If none of the visible cameos is left, the strip returns to its top.

## What a cameo shows

A cameo is drawn from the art [`Cameo=`](/keys/cameo/) selects, or from the PCX picture [`CameoPCX=`](/keys/cameopcx/) names when that picture can be read. It is darkened when **Any of** these applies:

- it is a structure cameo and the house has an order outstanding in its own slot, which [the queue](/systems/production/#the-queue) covers: the structure slot for a structure, the defense slot for a defense;
- no switched-on structure could produce the type;
- the house owns as many of the type as a positive `BuildLimit=` allows, which [build limits](/systems/production/#build-limits) covers.

The cameo of the type in production is never darkened, whether its order is building, on hold or finished.

A darkened cameo still answers clicks. What happens depends on why it is dark:

- A structure cameo darkened by an outstanding order in its slot refuses a left click; see [Clicking a build cameo](#clicking-a-build-cameo).
- For the other two causes, a left click behaves as [the table below](#clicking-a-build-cameo) describes, but the order it sends is dropped because no structure can take it. A right click still removes a queued copy.

Those dropped orders do not play [`ScoldSound`](/keys/scoldsound/). That sound plays only when [the queue](/systems/production/#the-queue) refuses an order.

An empty cameo slot draws nothing, so the backdrop shows through it.

A superweapon cameo follows the superweapon's charge instead of production. It is never darkened, never shows a count, and a click on it never places a production order. [The superweapon cameo](/systems/superweapons/#the-sidebar-cameo) covers what it shows and what clicking it does.

### While an order runs

While a type is in production, its cameo shows a build clock from `GCLOCK2.SHP`. The clock frame is the order's [production step](/systems/production/#production-steps) plus one, so the 54 steps use frames 1 through 54 and frame 0 is never drawn. When the order finishes, the ready caption replaces the clock. An order on hold keeps its clock and adds the hold caption.

The top-right corner of a cameo shows how many of that type are outstanding: the one in production plus every queued copy. The count appears when it is 2 or more, and when it is 1 and that one is still waiting in the queue. It can reach at most one more than [`MaximumQueuedObjects`](/keys/maximumqueuedobjects/). When a count and the hold caption share the top row, the hold caption moves to the left edge.

### Captions and tooltips

With [`SidebarCameoText=yes`](/keys/sidebarcameotext/), each cameo is captioned with its name. A name wider than the cameo is wrapped at spaces and hyphens, with earlier lines stacked above later ones. The caption never shows the price.

The tooltip carries the price. It shows the price alone while captions are on, and the name and price while they are off. A superweapon's tooltip shows only its name.

In the modern interface the tooltip has a line each for the name, the price, a structure's power, and the build time in minutes and seconds. The build time is the one production would take now, with the country's multiplier, the power, the number of factories and the type's own build time keys counted in, at the game speed the match runs at. The superweapon timers count 15 game frames to the second at every speed, as in the original game. A darkened cameo with no production of its own has one more line:

| Line | Why the cameo is dark |
| --- | --- |
| Queue Busy | Another structure of its kind is under construction or waits to be placed. |
| Build Limit and a number | The house has as many as the type's [`BuildLimit=`](/keys/buildlimit/) allows. |
| A factory's name and Offline | Every structure that could build it is switched off or has no power. |

The classic interface keeps the one-line tooltip of Yuri's Revenge.

## Clicking a build cameo

Both mouse buttons act when pressed, not when released.

Structures, defenses, vehicles, ships, infantry and aircraft each have their own production line. Each row below describes what the clicked cameo's line has on order at the time of the click.

| What the cameo's production line holds | Left click | Right click |
| --- | --- | --- |
| Nothing on order | Starts it, announced | Nothing |
| Another type on order (building, on hold, finished or queued) | Queues it, silently | Removes one queued copy of this type, if it has one |
| This type building | Queues another, silently | Puts the build on hold, announced |
| This type on hold | Resumes it, announced | Removes a queued copy first if one exists, otherwise cancels and refunds it; announced either way |
| This type finished (vehicle, ship, infantry or aircraft) | Asks the factory to let it out | Removes a queued copy first if one exists, otherwise cancels and refunds it; announced either way |
| This type finished (structure) | Enters placement mode | Cancels and refunds it, announced, and leaves placement mode |
| This type finished, no factory left to build it | Removes a queued copy first if one exists, otherwise cancels and refunds it; announces that there is no factory either way | Removes a queued copy first if one exists, otherwise cancels and refunds it; announced either way |

Queuing plays no announcement, so a second click on a cameo that is already building seems to do nothing until the count appears.

A right click never starts anything. Where it cancels, it removes a queued copy before touching the object in production, so one right click undoes one extra left click.

With Shift held in the modern interface, or in the classic one under Ares rules, a left click on a unit or infantry cameo queues [`ShiftQueueCount`](/keys/shiftqueuecount/) units at once, five by default, fewer when the factory's queue has fewer places left. A right click with Shift cancels every copy of that type the factory holds, queued and in production, in one step. When the object in production is building, the first Shift right click suspends it, as a plain right click does, and the next one cancels the copies.

A right click on any cameo whose type is in production also leaves placement mode, even when the structure being placed belongs to another cameo.

Structures are never queued, so the queuing rows do not apply to them. While the house has a structure order outstanding in the same slot (building, on hold, or finished and waiting to be placed), a left click on any *other* cameo of that slot is refused. A defense has its own slot, so a structure order and a defense order do not refuse each other. The engine announces that there is no factory and sends no order.

The cameo of the outstanding structure order still answers: a left click resumes the order when it is on hold and enters placement mode when it is finished. While that structure is building, a left click on its own cameo is refused like the others.

## Scrolling the strips

The two arrows below the cameos scroll the shown tab's strip by a screenful, and both arrows move it the same distance. The left arrow shows later cameos and the right arrow shows earlier ones. A click acts when the button is released, so holding a button down does not repeat the scroll. A click that moves the strip plays `GUITabSound`. A click on an arrow already at the end it moves toward plays [`ScoldSound`](/keys/scoldsound/). The other tabs' strips keep their own positions.

An arrow is enabled only when the shown tab holds more cameos than fit on the screen. When the whole list fits, both arrows are disabled and ignore clicks, and their tooltips add `(Disabled)`. The tooltips read Down Scroll Arrow for the left arrow and Up Scroll Arrow for the right one.

An observer's panel holds no cameos, so its arrows stay disabled. In gamemd an observer's arrows scroll a list of houses, one house per click. OpenYR does not draw that list yet.

Twelve commands do the same from the keyboard, and every one of them moves only the shown tab's strip. The Structure List and Unit List commands move the shown strip just as the Sidebar commands do.

| Motion | Commands |
| --- | --- |
| One row up | [Sidebar Up](/commands/sidebarup/), [Structure List up](/commands/leftsidebarup/), [Unit List Up](/commands/rightsidebarup/) |
| One row down | [Sidebar Down](/commands/sidebardown/), [Structure List Down](/commands/leftsidebardown/), [Unit List Down](/commands/rightsidebardown/) |
| A screenful up | [Sidebar PageUp](/commands/sidebarpageup/), [Structure List PageUp](/commands/leftsidebarpageup/), [Unit List PageUp](/commands/rightsidebarpageup/) |
| A screenful down | [Sidebar PageDown](/commands/sidebarpagedown/), [Structure List PageDown](/commands/leftsidebarpagedown/), [Unit List PageDown](/commands/rightsidebarpagedown/) |

Turning the mouse wheel forward runs Sidebar Up, and turning it back runs Sidebar Down, wherever the pointer is.

:::caution[When the scroll commands play ScoldSound]
The four Sidebar commands, including the mouse wheel, play `ScoldSound` when the shown strip cannot move. The eight Structure List and Unit List commands never play it, although the arrow buttons for the same motion do.
:::

A strip moves one whole row per update, so a screenful takes one update per row. A partly scrolled row is never drawn.

## The rest of the panel

### The power bar

The bar's height follows the total rated output and drain of the player's structures. The larger that total, the closer the bar comes to the full height of the strips, and it always shows at least one pip. [The power page](/systems/power/#player-feedback) covers why those ratings and the house's actual power tally can disagree.

The colors come from the actual tally. Red is the power being consumed, yellow is the first 100 units of surplus, and green is any surplus beyond that. A house whose output is below its drain has no surplus, so its bar is entirely red. Rounding leftovers from the three bands are also added to red.

When the figures change, the bar adjusts one pip at a time: the red band first, then green, then yellow. A growing bar slows down as it nears its target height. Any change to output or drain also blinks a white pip five times at the top of the colored pips, starting once the bar has stopped moving.

Hovering over the bar shows the house's output and drain.

### The credit readout

The readout counts toward the house's money instead of jumping to it. Each step closes one eighth of the remaining gap, moving at least 1 and at most 143 credits. The readout takes a step every update while rising, but only every third update while falling, so money leaves the display three times more slowly than it arrives. It never shows less than zero.

Each step plays a [`CreditTicks`](/keys/creditticks/) sound at half volume: the first entry while the figure rises, and the second while it falls.

While a scenario's mission timer runs, the timer is shown beside the readout. A reminder is spoken at exactly 20, 10, 5, 4, 3, 2 and 1 minutes remaining.

For an observer, the readout shows the elapsed match time instead and plays no ticks. [Observers and coach mode](/systems/observers/) covers that display.

### The radar pane

The pane sits below the credit readout. [The radar map](/systems/map-visibility/#the-radar-map) covers what raises and lowers it and what it draws while showing the map. Besides the map, the pane can show the multiplayer name and kill list, an in-game movie, or its blank frame.

With something selected, a left click in the radar picture can act as a click on that cell in the tactical view. It does so when the selection's action there is a move, blocked move, attack, enter, capture, sabotage or harvest. Any other left click, including every click with nothing selected, recenters the tactical view on that cell. The new view is kept within the playable area.

A right click in the radar picture recenters the view in the Classic control scheme, as in Yuri's Revenge, and keeps the selection. In the Modern scheme it clears the selection, unless [`MinimapRightClick`](/keys/minimaprightclick/) is on.

:::caution[Radar Toggle does nothing in a campaign]
[Radar Toggle](/commands/toggleradar/) switches the pane between the multiplayer name and kill list and the radar map, or the blank frame when the player has no radar. In a campaign game the command does nothing. Nothing else shows the name and kill list, so a campaign never shows it.
:::

### The diplomacy and options buttons

In the classic interface, the two buttons above the radar pane are diplomacy on the left and options on the right. In a skirmish or network game the modern interface has both in its top row of buttons, and in a campaign only options. Options opens the same menu as [Options](/commands/options/). In a campaign, and in a Cooperative game against other machines, diplomacy opens the mission briefing text. In skirmish and every other multiplayer game it opens the [Players window](/systems/players-window/).

### The mode buttons

The two buttons above the tabs toggle the same modes as [Repair Mode](/commands/togglerepair/) and [Sell Mode](/commands/togglesell/), in that order from the left. Clicking either one plays `GUIMainButtonSound`. The modern interface's row holds, from left to right, a beacon button, sell, a power button when the rules set `TogglePowerAllowed=yes`, and repair. [Waypoint Mode](/commands/waypointmode/) has no button, and neither does [Power Mode](/commands/togglepower/) in the classic interface.

## The superweapon sidebar

With [`SuperWeaponSidebar=yes`](/keys/superweaponsidebar/) in the `[Sidebar]` section of UIMD.INI, the local player's superweapon cameos are also drawn in columns at the left of the map area, in the classic and the modern interface. The cameos on the second tab stay where they are. The column is not drawn for an observer.

A weapon is listed when the sidebar holds its cameo and its type allows it. [`SuperWeaponSidebar.Allow`](/keys/superweaponsidebar.allow/) decides, and a weapon that does not say follows [`SuperWeaponSidebar.AllowByDefault`](/keys/superweaponsidebar.allowbydefault/). A weapon whose [`SuperWeaponSidebar.RequiredHouses`](/keys/superweaponsidebar.requiredhouses/) is not empty is listed only for the countries in it. The list keeps the order of the second tab, except that weapons whose [`SuperWeaponSidebar.PriorityHouses`](/keys/superweaponsidebar.priorityhouses/) name the player's country come first.

Each cameo is 60 pixels wide and 48 tall and shows the weapon's cameo with the same charge clock, caption and darkening as on the tab. The first cameo's top left corner is 2 pixels from the top left of the map area in the classic interface and 6 in the modern one, below the toggle button and the top picture when the side has them. The columns end above the command bar, and the whole column area is at most a third of the map area wide.

- A column holds [`SuperWeaponSidebar.Max`](/keys/superweaponsidebar.max/) cameos in its first column, or as many as fit the height when that is 0. With [`SuperWeaponSidebar.Pyramid=yes`](/keys/superweaponsidebar.pyramid/) each later column holds one fewer; with `no` each holds the same number.
- Cameos fill the first column from the top, then the next column. At most [`SuperWeaponSidebar.MaxColumns`](/keys/superweaponsidebar.maxcolumns/) columns are used, fewer when the width does not allow them. A cameo that fits in no column is not shown.
- A cameo's rows are [`SuperWeaponSidebar.CameoHeight`](/keys/superweaponsidebar.cameoheight/) pixels apart. Columns are 60 pixels wide plus [`SuperWeaponSidebar.Interval`](/keys/superweaponsidebar.interval/), and a cameo sits [`SuperWeaponSidebar.LeftOffset`](/keys/superweaponsidebar.leftoffset/) pixels inside its column.

A side can add pictures, named in its own section in the rules. [`SuperWeaponSidebar.TopPCX`](/keys/superweaponsidebar.toppcx/), [`SuperWeaponSidebar.CenterPCX`](/keys/superweaponsidebar.centerpcx/) and [`SuperWeaponSidebar.BottomPCX`](/keys/superweaponsidebar.bottompcx/) are drawn at the left edge of each column that holds a cameo: the top above the first cameo, the middle at every row and the bottom below the last. [`SuperWeaponSidebar.OnPCX`](/keys/superweaponsidebar.onpcx/) and [`SuperWeaponSidebar.OffPCX`](/keys/superweaponsidebar.offpcx/) are the toggle button in the top left corner of the area, shown while the cameos are shown and hidden. A left click on it hides every cameo, and the button stays so that another click shows them again. The setting is not saved.

A left click on a cameo does what a left click on the weapon's cameo on the second tab does, and a right click cancels aiming. Moving the mouse over a cameo shows the weapon's name to its right. The cameos, the pictures and the toggle button take clicks, so the map does not select or order under them, and the pointer is the normal arrow over them. The gaps between columns pass clicks to the map.

With [`SuperWeaponSidebarKeysEnabled=yes`](/keys/superweaponsidebarkeysenabled/) in `[GlobalControls]`, the commands [`SuperWeaponSidebarFire1`](/commands/superweaponsidebarfire1/) to [`SuperWeaponSidebarFire10`](/commands/superweaponsidebarfire10/) fire the first ten listed weapons. With [`ToggleSuperWeaponSidebarKeyEnabled=yes`](/keys/togglesuperweaponsidebarkeyenabled/), [`ToggleSuperWeaponSidebar`](/commands/togglesuperweaponsidebar/) hides and shows the cameos.

## The power and harvester counters

Two optional readouts show beside the credits. Both are off until the player turns on [`ShowSidebarCounters`](/keys/showsidebarcounters/) or a mod shows them, and neither is drawn for an observer. With the option on, a counter shows unless UIMD.INI says `PowerDelta.Show=no` or `HarvesterCounter.Show=no` for it. [`PowerDelta.Force=yes`](/keys/powerdelta.force/) and [`HarvesterCounter.Force=yes`](/keys/harvestercounter.force/) show a counter whatever the option and `Show` say; they go in `[Sidebar]` of UIMD.INI, of the rules file or a mod's rules overlay, or of a map. A counter with `Show=yes` shows for every player, as in Phobos. [Interface keys from Phobos](/systems/interface-keys/#sidebar) has the colors and places that a side can give them. In the classic interface they are printed at the two ends of the credit readout, power at the left and harvesters at the right. In the modern interface they are printed along the bottom of the radar pane, power at the left and harvesters at the right.

The power counter shows the power the local player makes minus the power its structures use, with a plus sign when it is zero or more. The number is green while the power used is no more than [`PowerDelta.ConditionYellow`](/keys/powerdelta.conditionyellow/) of the power made, yellow above that, and red above [`PowerDelta.ConditionRed`](/keys/powerdelta.conditionred/). It is yellow when nothing is made and nothing is used, and gray while a power blackout is running.

The harvester counter shows the harvesters at work and all harvesters as `active/total`, after the text of [`HarvesterCounter.Label`](/keys/harvestercounter.label/) when it is set. The count covers the player's vehicles whose type has [`Harvester=yes`](/keys/harvester/) or [`Enslaves=`](/keys/enslaves/). One is at work while its mission is harvest, return, unload, move or enter, and the count is taken twice a second. The number is red when the harvesters at work are [`HarvesterCounter.ConditionRed`](/keys/harvestercounter.conditionred/) of the total or fewer, yellow when they are [`HarvesterCounter.ConditionYellow`](/keys/harvestercounter.conditionyellow/) of the total or fewer, and green otherwise.

## The command bar

The command bar fills the bottom 32 rows of the screen to the left of the panel. It holds a row of command buttons, and the round cap at its left end closes it into a plain strip or opens it again. The bar starts open in every game.

UIMD.INI picks the buttons with [`ButtonList`](/keys/buttonlist/): the `[AdvancedCommandBar]` list in a campaign or skirmish, and the `[MultiplayerAdvancedCommandBar]` list in any other game. The buttons sit left to right in list order, one per button slot. Each name takes up a slot even when the engine does not know it, so an unknown name leaves a gap. A button whose slot falls past the right end of the bar is not shown, so a narrow screen shows fewer buttons.

| Name | What a click does |
| --- | --- |
| `Team01`, `Team02`, `Team03` | Makes the selection into that team while the team is empty, as [Create Team 1](/commands/teamcreate-1/) does for team 1; otherwise selects the team, as [Select Team 1](/commands/teamselect-1/) does |
| `TypeSelect` | Selects every on-screen unit of the selected types, as [Select Type](/commands/selecttype/) |
| `Deploy` | Deploys the selection, as [Deploy](/commands/deployobject/) |
| `Guard` | Puts the selection on guard, as [Guard](/commands/guardobject/) |
| `Stop` | Stops the selection, as [Stop](/commands/stopobject/) |
| `PlanningMode` | Toggles planning mode. Each click plans an order for every selected unit that can move, and the planned orders run when the mode ends. The mode ends when the planning key (Z by default) is released or when this button is clicked again |
| `AttackMove` | Arms an attack-move, as [Attack move](/commands/attackmove/) does |
| `Cheer` | Makes the player's infantry cheer, as the `AllToCheer` command does |
| `Beacon` | Starts beacon placement, as the `PlaceBeacon` command does |

## What is fixed in the engine

No setting changes the classic panel's layout. Its width, the four tabs, the positions of its buttons and cameos and the size of a cameo slot are fixed in the engine. The first side's panel places its buttons and cameos a few pixels differently from the other sides' panels. So are the one-row step of the Sidebar Up and Sidebar Down commands, the timing of the power bar's blink, and the timing of the radar animation.

The classic panel always sits on the right edge of the screen. Neither `RA2MD.INI` nor the rules can move it.

In the modern interface, the Sidebar rows setting on the Graphics page picks how many rows of cameos show, four by default, as far as the screen's height allows.

The number of cameos a classic strip shows depends on the screen height. The panel shows as many rows of two 50-pixel cameos as fit between the top of the cameo area and the scroll arrows, at least one row and at most 30. A taller screen therefore shows more cameos and a shorter one fewer. The backdrop repeats its middle piece once per row.

The art filenames are fixed as well. The table lists each file the panel draws.

| File | What it draws |
| --- | --- |
| `SIDE1.SHP`, `SIDE2.SHP`, `SIDE3.SHP` | The backdrop's top piece, its repeating middle piece and its bottom cap |
| `ADDON.SHP` | The trim panel below the bottom cap |
| `R-UP.SHP`, `R-DN.SHP` | The scroll arrows, shared by every tab |
| `TAB00.SHP` to `TAB03.SHP` | The four tab buttons |
| `REPAIR.SHP`, `SELL.SHP` | The two mode buttons |
| `DIPLOBTN.SHP`, `OPTBTN.SHP` | The diplomacy and options buttons |
| `GCLOCK2.SHP` | The build clock, also drawn over a recharging superweapon |
| `DARKEN.SHP` | The overlay drawn over a darkened cameo |
| `XXICON.SHP` | The cameo used when `Cameo=` is absent or names a file that cannot be found |
| `POWERP.SHP` | The power bar's pips |
| `TOP.SHP` | The piece between the credit readout and the radar |
| `RADAR.SHP` | The radar frame and its open and close animation |
| `RADARY.SHP`, `RADARYURI.PAL` | The same animation and its palette, for a side with [`Sidebar.YuriFileNames=yes`](/keys/sidebar.yurifilenames/) |
| `TABS.SHP` | The mission timer's backdrop, and the credit readout's when `CREDITS.SHP` is missing |
| `CREDITS.SHP` | The credit readout's backdrop, redrawn under each new figure |
| `LSPACER.SHP`, `LENDCAP.SHP`, `RENDCAP.SHP` | The command bar's strip and its left and right end caps |
| `BTTNBKGD.SHP` | The backdrop of each command bar button slot |
| `BUTTON00.SHP` to `BUTTON10.SHP` | The command bar's buttons, in the order of the table above |
| `SIDEBAR.PAL`, `CAMEO.PAL` | The palettes for the panel's art and for the cameos |

Each side has its own numbered set of archives, and they give the panel its per-side look. The number is the side's position in `[Sides]`, except that the third side shares the second's, and [`Sidebar.MixFileIndex`](/keys/sidebar.mixfileindex/) in the side's section sets it. When the player's side is set up, the engine unmounts the previous side's archives, mounts the new side's, and loads the backdrop, mode buttons, tab buttons, scroll arrows, `SIDEBAR.PAL`, power pips, radar frame, the piece above it, build clock, credit backdrop, diplomacy and options buttons and tab art again. Every cameo, including the `XXICON.SHP` fallback, is also fetched again after the new side's archives are mounted. A copy of any of these files in a side's archives therefore changes the panel for that side.

The darken and `CAMEO.PAL` art is loaded once at startup and does not change with the side.

The modern interface draws its own frames and icons. It colors them blue, red or purple for the first, second and third side, and a later side takes the hue of its first country's color scheme or the color of [`Hud.Color=`](/keys/hud.color/).

## Parsed settings without effect

[`TimerWarning`](/keys/timerwarning/) is read but changes nothing. The mission timer's tab looks the same whether or not the time left is inside that many minutes.
