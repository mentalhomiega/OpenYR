---
title: Draw animations from render items
category: internal
release: 0.2.0
targets:
- type: key
  id: RenderItems
  effect: changed
credit:
- MentalHomiega
---

Animations are now drawn from render items, as terrain objects are, and the game fills an item again only when its object changed. The picture does not change. [`RenderItems=no`](/keys/renderitems/) draws animations from the game objects as before.
