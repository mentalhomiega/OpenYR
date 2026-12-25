---
title: Close the game with the window's close button
category: fix
release: 0.2.0
targets:
- type: system
  id: leaving-a-match
  effect: changed
credit: [MentalHomiega]
---

The window's close button and Alt+F4 now close the game from the menus, the lobbies, the pause menu and a replay, where they did nothing before. During a match they leave it as Leave Match does and then close the game, instead of returning to the main menu. A player who closes the game in a LAN room leaves the room for the others as well.
