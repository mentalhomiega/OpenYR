---
title: Keep buildable ground and aircraft at the map edge after a load
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

After a saved game was loaded, a computer player took every cell for open ground when it looked for a place for a structure, until something changed the cell. An aircraft that stood just outside the map area at the time of the save lost its hold on the map, so it could be left there. Both now go on as they were when the game was saved.
