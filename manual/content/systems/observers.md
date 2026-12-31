---
title: Observers and coach mode
summary: "Observers who watch a skirmish or network game without playing, what a player given the whole map sees, and what coach mode lets a defeated player keep."
category: multiplayer-networking
keys:
  - MultiplayPassive
  - ShroudGrow
  - ShroudRate
  - FogRate
  - CreditTicks
  - SpectatorPage
related:
  - type: format
    id: spawn-ini
  - type: format
    id: save-games
  - type: system
    id: replays
  - type: system
    id: map-visibility
  - type: system
    id: cloaking
  - type: system
    id: multiplayer-score-screen
  - type: system
    id: sidebar
  - type: system
    id: veterancy
  - type: system
    id: power
  - type: system
    id: ion-storms
---

A client seats an observer by listing the seat under `[IsSpectator]` in [the launch file](/formats/spawn-ini/#who-is-playing). The observer watches from the first frame and never plays. In the skirmish screen, the LAN lobby and the CnCNet room, a person watches by choosing Spectator as their country.

In the LAN lobby and the CnCNet room, a spectator takes no seat on the map, and a room holds up to 16 people, players and spectators together. Once the map's seats are filled, a person who joins watches. The host turns this off with `/spectators off`, and a mod can force it either way with `Spectators=` under `[Lobby]` in its [`mod.ini`](/formats/mod-ini/).

Each observer still gets a house. The house uses the country the launch file gives the seat, so the sidebar art and the EVA voice follow that country. It starts defeated and receives no start position, construction vehicle or starting units. The observer's view opens on the start position of a randomly chosen playing house, or on the center of the map when no house has one.

An observer's house holds no alliances. The launch file's alliance entries for the seat are ignored, and so are other seats' entries that name it. No house can ally with it during play, and it cannot ally with another house.

Because the house starts defeated, it never counts among the houses or people still playing when the game decides whether the match is over. It cannot surrender.

An observer does not appear on the [score screen](/systems/multiplayer-score-screen/), in the radar pane's name and kill list, or in the statistics report.

An observer's house is still an observer after a [saved game](/formats/save-games/) is loaded. A launch file that resumes a network game's save must mark the same seats as watching, or the game refuses to load the save.

An observer owns nothing, and a defeated player's objects are destroyed when the defeat is accepted. The [Destroy all of...](/mapping/actions/taction-house-destroy-all/) action describes what that takes. Mind control is the exception. A unit the defeated player holds keeps the defeated player as its owner, and a unit another house holds from the defeated player survives under that house and [goes to the Civilian house](/systems/mind-control/#letting-go) once it is let go.

## The whole map

An observer is given the whole map, and so is a defeated player in a match without [coach mode](#coach-mode). Both see the match the same way:

| Subject | What is shown |
| --- | --- |
| Shroud and fog | Every cell is revealed and unfogged, and the fogged stand-ins for structures are discarded. Neither [regrowth pass](/systems/map-visibility/#losing-ground-again) covers the map again, and neither does [Reshroud map](/mapping/actions/taction-reshroud/) or its [team mission](/mapping/missions/tmission-reshroud/). |
| Radar | The pane stays up whatever the [power](/systems/power/#radar) and [ion storm](/systems/ion-storms/#radar) tests say, and it shows the whole map. |
| Hidden objects | A cloaked object is drawn shadowy and can be selected. Cloaked and underground objects are plotted on the radar. None of them raises a [detection](/systems/cloaking/#on-the-radar) event. |
| Decorations | Every house's objects show cargo pips, [rank insignia](/systems/veterancy/#rank-display) and the healer's cross. A selected structure that generates power shows its house's power output and drain. A selected factory shows the cameo of what it is building only when the observer's country has spied on it ([infiltrating it](/systems/capture/#infiltrating-it)). A tooltip names an object by its type, not as an enemy. |
| Disguises | They hold, as they do for every player except the owner. |
| Chat | Messages can go to everyone. An observer can also message the other observers. A team or private message cannot be opened ([in-game chat](/systems/chat/)). |

Clicking an object of a defeated player therefore only selects it for viewing and gives no order.

## Commands

A watcher cannot use the `PlaceBeacon`, `NextObject`, `PreviousObject`, `CombatantSelect`, `HealthFilter`, `VeterancyFilter`, `TypeSelect` and `AllToCheer` commands, and planning mode does not start. In a network match, a watcher's game speed change is not sent to the other players. Coach mode leaves these to a defeated player.

## What an observer hears

EVA speaks most lines only to the house they concern: money, silos, power, a lost unit or structure, a harvester or base under attack, a superweapon, the sidebar, and the house's own defeat or victory. An observer owns nothing and is never given a win, so it hears none of these lines. When the match ends for it, the loss caption appears without the defeat voice line.

Lines spoken to everyone still reach an observer. These include another player's defeat, a missile launch, an approaching ion storm, and anything a scenario scripts. The text messages that announce a defeat or a departure appear as they do for every player.

Radar events follow the same rule: the only ones an observer sees are those a scenario scripts.

## The modern interface

In the modern interface, a person who watches gets a screen of their own in place of the build panel and the command bar. Three kinds of viewer get it: a spectator, anyone who plays a [replay](/systems/replays/), and a player who was beaten or surrendered in a network match that others play on, once none of their allies is left in it. While an ally still plays, a beaten player keeps the build panel, and the top of the map reads "You are out. To leave: Options, Leave Match".

- At the top left are the Options button and a menu that picks the page of the table under it. The table has one row for each player, in the player's color. A beaten player's name is struck through. The mouse wheel scrolls a table too long for the screen.
- At the top center is the match clock.
- At the top right is the minimap. The menu under it shows the whole map or the match as one player sees it. Below that stand the values of the selected objects, for each owner.
- At the bottom right is a card with the picture, name, kind, owner, cost and strength of one selected object.
- A beaten player also gets a "You are out" notice with a Leave Match button at the bottom center.

| Page | What the table shows |
| --- | --- |
| None | No table |
| Basic | Cash, power used and made, kills, losses, score, orders in the last minute (APM), and camera moves in the last minute (Camera) |
| Economy | Income in the last minute, ore harvested, money spent, harvesters, refineries and oil derricks |
| Combat | The value destroyed and lost, units and buildings killed and lost, and the value of the army |
| Army | A picture with a count for each kind of unit, the most valuable kind first |
| Production | What each player builds: buildings, defenses, infantry, vehicles, ships and aircraft, each with its progress |
| Support powers | A picture for each superweapon and support power, with the time left |

[`SpectatorPage`](/keys/spectatorpage/) remembers the page. After a saved game is loaded, the figures for harvest, income, value destroyed and lost, and APM start from zero.

A selection box selects the units of several players together. Selecting gives no order.

## The classic sidebar and credit readout

In the classic interface the [sidebar](/systems/sidebar/) stays up, with nothing on either strip. Its credit readout shows how long the match has run instead of money. The time counts real seconds while the game is not paused, and reads `Time:MM:SS`, or `Time:HH:MM:SS` once the match has run an hour. The readout plays no [`CreditTicks`](/keys/creditticks/) sound.

## Coach mode

`CoachMode=yes` in the launch file's `[Settings]` section decides what a defeated player keeps. Only the launch file can turn it on; the menu lobbies have no such option.

Without coach mode, a defeated player is given [the whole map](#the-whole-map), as an observer is, and can only send messages to everyone.

With coach mode, defeat leaves the player's view and chat as they were:

- Nothing is revealed at defeat. The fog stays drawn, the regrowth passes keep running, and the player goes on seeing what their allies reveal under [`AllyReveal=yes`](/keys/allyreveal/).
- The radar goes down with the player's radar structure, unless the map gives everyone radar. An [ion storm](/systems/ion-storms/#radar) still takes it down.
- Hidden enemy objects and enemy decorations stay hidden.
- Team and private messages stay open, so the player can keep talking to their allies.

With or without coach mode, a defeated player keeps their row on the score screen, in the radar pane's name list and in the statistics report.

## When the match ends

The game checks whether the match is over each time a house is defeated. A scripted [Destroy all of...](/mapping/actions/taction-house-destroy-all/) action runs the same check. A house whose country sets [`MultiplayPassive=yes`](/keys/multiplaypassive/), such as `Neutral`, is not counted.

After a defeat, the match ends when either of these holds for the houses still alive:

- They are one side, meaning every pair of them is allied in both directions.
- No person is among them, unless the only people in the match are observers. An observer's house starts defeated, so it never counts.

Otherwise the match goes on: some two houses still alive are not allied in both directions, and a person is still alive. When the match ends, each person's house wins if it is still alive and loses if it was defeated.

A match in which every person watches runs until the houses still alive are one side. A match whose houses all start on one side ends at the first defeat, because its survivors are one side.

## Seating

Any number of people may watch. The game refuses a launch file in which every person watches and no computer plays. A match where every person watches runs until one side is left.

One person may play alone beside observers. With no opponent, that match ends when the player is defeated.

When an observer [leaves](/systems/leaving-a-match/), the departure is announced as any other player's is. The observer's house has nothing to hand to the computer.

## Watching a running match

The host of a LAN game can switch on Late Spectators in the room. The switch is off whenever a room opens. People on the same network can then watch the match after it has started: the running game in the Network games list has a Watch button. They see the match with a delay of three minutes, or of what the mod's [`LateSpectatorDelay`](/formats/mod-ini/) says, and cannot give orders. Up to four people can watch. The Unlimited switch beside it in the room lifts that limit; the game itself stops at 1000, with at most four from one address. Each spectator takes a part of the host's network speed.

A late spectator has no seat in the match. The players' machines wait for nothing from them, and their leaving is not announced. They need the same build of the game and the same mods as the host.

The host of a CnCNet room has the switch as well, without Unlimited. The game then stays in the lobby's list while the match runs. Selecting it turns the Join button into Watch, which needs the room's password. The players of a match cannot watch it. All spectators together take up to 64 KB a second of the host's upload.

The host sees who watches in the [Players window](/systems/players-window/) and can remove a spectator there. The spectator's game says that the host removed them, and nobody at the same network address can watch that match again. Somebody who comes back from another address is not recognized. In a CnCNet match the name is refused in place of the address.

The stream comes from the host's machine. When the match is decided, the part still held back is sent at once. When the host leaves before that, spectators still get it with the delay as long as the host's game stays open. When the players go back to a saved point of the match, the view ends there.
