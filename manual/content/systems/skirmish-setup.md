---
title: Skirmish setup
summary: "Seats the person and up to 15 computer players in a skirmish from a player list that gives each one a country, color, start position, team and difficulty."
category: multiplayer-networking
keys:
  - SkirmishUnlimitedColors
  - Handle
  - Color
  - Side
related:
  - type: system
    id: difficulty
  - type: system
    id: ui-files
  - type: format
    id: spawn-ini
---

The skirmish setup screen lists one row for each player: the person at the keyboard first, then the computer players. LAN and online rooms use the same screen, with a chat under the list.

Add Computer adds a computer player with the AI, difficulty and style of the last one, up to 16 players in all. Once every start position of the map is taken, an added player [starts on open ground](/systems/starting-forces/#the-start-position), and a note says how many do. Click a computer player's name to pick it; Remove then takes that one out, or the last one when none is picked. Changing to a map with fewer start positions hides the rows it cannot seat.

Every row has a country, a color, a team and a start position, and the last column shows the player's status. For a computer player the status is a button with its difficulty and, for a Tactician, its style. In the classic menus the tip of the button names the style. It opens a window with these choices:

| Choice | Effect |
| --- | --- |
| AI | Classic plays the original computer player. Improved plays it [with its blind spots fixed](/systems/ai-base-building/#the-computer-ai-option). Tactician [plans its own base, army and attacks](/systems/advanced-ai/). |
| Difficulty | Easy, Medium or Hard. |
| Style | Which [playing style](/systems/advanced-ai/#playing-styles) a Tactician has: Balanced, Rusher, Defender or Raider. Random picks one of them in each match. The other AIs have no styles, and the box is disabled for them. |
| Copy To All | Gives every computer player this one's AI, difficulty and style. |

A computer player is named after its AI. A number follows only when the same AI is there more than once: two Classic players and one Improved are "Classic 1", "Classic 2" and "Improved". The match, the score screen, the messages and replays show the same names.

With a mod that declares lobby modes, a co-op or challenge map sets the seats itself: the player is on team A, and each computer seat the map names is a locked row with its country, color, start and team. Those players use the Classic AI.

A game with no computer player starts with the person alone, whatever the person's team. A game with computer players starts only when its players are not all on one team; otherwise the screen says so and stays open. A game with more players than the map's start positions and the added seats hold shows a message and keeps the screen open. Choosing Spectator as the first row's country makes the person [watch](/systems/observers/) the computer players.

## The options

Game Options opens a window with the options in four groups: Match, Rules, Spectators and World. Defaults sets every option back to the value of the rules, except those a mode or a map fixes. With a mod that declares its own game options, those take the place of the stock ones.

Changed Options, at the right of the screen, lists the options whose value differs from the default.

In a LAN or online room only the host changes the computer players and the options. A guest sets the guest's own row, and can open the options window to read it.

## Country, color and start

- The country box offers Random and the countries whose [`Multiplay=`](/keys/multiplay/) entry is on. A computer player given Random draws its country as it does in a game started from a launch file; the person's Random is settled when the game starts.
- The color box offers the eight lobby colors listed under [`Color`](/keys/color/). Colors never repeat: choosing one that another row holds hands that row the color this row had.
- The color button opens the free color picker, which also sets a color that is not one of the eight. See [Free colors](#free-colors).
- The start box offers Random and the numbers of the map's start positions, as the map editor numbers its waypoints from 1. A numbered start is held by one row at a time, and choosing a start another playing row holds swaps the two. Rows set to Random draw from the positions nobody named.

## Free colors

The picker in the modern menus holds a square for hue and saturation, a slider for brightness, and 22 presets: the eight lobby colors, then 14 more, seven of which are chosen to stay apart for people with red-green color blindness. It shows the chosen color as red, green and blue values with the hex code, as hue, saturation and brightness, and by the name of the closest of the eight lobby colors. A strip of sixteen steps shows the shades that the player's units and buildings are drawn from, lightest first.

A color with a brightness below 96 is raised to 96. The picker refuses a color that looks too much like another row's color to someone with normal, red-blind or green-blind vision, and says so. Two lobby colors are never compared, since the lobby already keeps them apart. A row with a free color keeps its lobby color as its seat, and the free color decides only how the row is drawn: the game plays the same with any color. The color goes to the other machines of a network game with the rest of the player's choices. A game started from a launch file gives a seat a free color with [`ColorRGB=`](/formats/spawn-ini/).

## Teams

A team box offers None and teams A to D. Players on the same team start the game allied with each other, in both directions. A player on no team is allied with nobody.

## A game with no computer player

With no computer player in the list, the person plays alone. No opponent existing does not end the game. It ends when the person's house is defeated, when the person quits, or when a trigger on the map ends it. In such a game the person's team has no effect.

## Difficulty

Each computer player plays at the difficulty its row names. Hard gives the house the `[Easy]` section of the rules, Medium `[Normal]` and Easy `[Difficult]`, which are the [slots](/systems/difficulty/#from-the-setting-to-a-slot) a computer house reads at the Hard, Medium and Easy settings. The person plays at the middle slot.

## What the game remembers

Leaving the screen, whether to play or to cancel, writes the setup to `[Skirmish]` in `RA2MD.INI`:

- `Map` holds the file name of the chosen map.
- `Slot1` to `Slot16` hold the rows. Each value holds eight numbers separated by commas: who holds the seat (0 or 1 nobody, 2 an Easy, 3 a Medium and 4 a Hard computer player), the country's number in the rules' list or `-1` for Random, the color position, the start number or `0` for Random, the team, the free color, which is `0` for the lobby color, the AI, `0` for Classic, `1` for Improved and `2` for Tactician, and the style, `-1` for Random, `0` for Balanced, `1` for Rusher, `2` for Defender and `3` for Raider. A row saved without an AI takes the one under `ComputerAI`, and one saved without a style has Random.
- `ExtraSeats` holds the number of seats added past the map's start positions. A setup saved without it gets as many added seats as reach its last computer player.
- `Units`, `Credits`, `Tech` and `Speed` hold the unit count, the credits, the tech level and the game speed. `Bases`, `Crates`, `Fog`, `Bridges`, `Redeploy`, `ShortGame`, `Engineer`, `SuperWeapons` and `BuildOffAlly` hold the switches as `0` or `1`, and `ComputerAI` holds the AI picked last, which the first computer player added gets.

The screen reads these keys each time it opens. The setup therefore comes back after a game started from the screen ends, after a cancel, and after the game is closed and started again. A switch or number the file lacks leaves that setting at the rules' value.

The remembered map is used only while its file is on hand; otherwise the first map that is on hand takes its place. A map with fewer start positions than the saved players keeps the rows it can seat, and the rows past its last start position stay in the file. A country or start that the lists no longer hold becomes Random. A number for the seat's holder past the last is held at the last.

Until the screen has written its options, Fog Of War, Re-Deployable MCV, Multi Engineer, Superweapons, Build Off Ally, Short Game, Game Speed and Computer AI show the values of the `[MultiplayerDialogSettings]` section in the rules, as [multiplayer rules](/formats/multiplayer-rules/) describes.

The first row's name, country and color are the multiplayer preferences kept under [`Handle`](/keys/handle/), [`Side`](/keys/side/) and [`Color`](/keys/color/), which the network lobby shares.

A game started from a [launch file](/formats/spawn-ini/) does not use this screen or `[Skirmish]`.

## Colors of a launch file

The color numbers of a launch file stand for the colors of the lobby. With `SkirmishUnlimitedColors=yes` in `[General]` they count the entries of `[Colors]` from 0 instead.
