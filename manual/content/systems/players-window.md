---
title: Players window
summary: "Lists who plays in a skirmish or network game, with their color, country, alliance and state, and changes alliances."
category: multiplayer-networking
keys:
  - AllyChangeAllowed
  - TogglePowerAllowed
related:
  - type: system
    id: observers
  - type: system
    id: sidebar
  - type: system
    id: leaving-a-match
  - type: system
    id: eva-speech
---

The Players window lists every house that plays or watches a skirmish or network game. A campaign mission has none.

It opens from:

- the button with two people in the modern build panel, between the wrench and the gear. With [`TogglePowerAllowed=yes`](/keys/togglepowerallowed/) the power button has that place, and the pause menu is the way in;
- Players in the pause menu. In the classic menu style only a skirmish has it;
- the Diplomacy button of the classic sidebar. In a Cooperative game against other machines that button opens the briefing instead.

A skirmish stops while the window is open. A network game goes on, and the window follows it.

## What it shows

| Column | What is shown |
| --- | --- |
| Color | The color the player has on the battlefield, and the name the lobby gives that color. |
| Name | The player's name, or for a computer player the name of its AI: Classic, Improved or Tactician. A number follows when several players have the same AI. |
| Country | The country's name. An enemy computer player whose country was left to chance reads Unknown, and after a saved game is loaded every enemy computer player does. Someone who is given the whole map sees every country. |
| Relation | You, Ally, Enemy, Ally offered for an offer the player made, or Offers alliance for one another person made. |
| State | Playing, Defeated, Left or Observer. |

An alliance that a computer player holds on its own side only is not shown, since the game does not announce it. An [observer](/systems/observers/) sees team numbers in the place of relations.

A player who left reads Left. When a computer plays on for them, the tip of that word says so, and the row reads Defeated once that computer is beaten.

## Spectators

On the machine that hosts a LAN or CnCNet match with [Late Spectators](/systems/observers/#watching-a-running-match) on, a Spectators group under the players lists the people who watch the running match. On a LAN each has the name they gave and their network address, and in a CnCNet match only their CnCNet name. Remove ends that person's view for the rest of the match. The players notice nothing of it. The other players do not see the group.

## Changing an alliance

The row of another person has a button when the game allows alliances and [`AllyChangeAllowed`](/keys/allychangeallowed/) is not `no`:

- Offer makes an offer. The alliance forms when the other player accepts.
- Accept forms the alliance the other player offered.
- Withdraw takes an offer back.
- Break ends the alliance for both players.

The button does the same as the alliance key does with one of that player's objects selected. It is gray while a change is on its way to the other machines, and when an alliance would leave the player no enemy. A defeated player, an observer and a computer player's row have no button.
