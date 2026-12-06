---
title: Keep what drawing remembers about objects out of saves and checksums
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit:
- MentalHomiega
---

Drawing the map used to write a few values into game objects that a save also stored: the row a sinking ship is cut off at, each object's redraw flag, a building's last screen rectangle, and the shroud and bridge drawing notes of a map cell. A save therefore depended on what the player had on screen, and the redraw flag was part of the single-player state checksum. These values are no longer saved or checksummed, and the first draw after a load works them out again. A ship that was sinking when the game was saved is cut off a few pixels lower after the load, because the row is measured again from the tilted hull.

Saves from earlier builds are not loaded, as with every change to the save layout.
