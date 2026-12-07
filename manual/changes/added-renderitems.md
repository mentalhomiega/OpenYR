---
title: Add RenderItems and draw terrain objects from render items
category: internal
release: 0.2.0
targets:
- type: key
  id: RenderItems
  effect: added
credit:
- MentalHomiega
---

Trees and other terrain objects are now drawn from render items that the game fills at the end of each game frame, a step toward drawing while the next game frame runs. The picture does not change. [`RenderItems=no`](/keys/renderitems/) draws them from the game objects as before.
