---
title: Handle the unit on the first dock of a destroyed structure
category: fix
release: 0.2.0
targets:
- type: system
  id: destruction-and-debris
  effect: changed
credit: [MentalHomiega]
---

The destruction of a structure now also reaches the unit on its first dock, which was left out before. A harvester that is unloading or on its way goes back to harvesting, where a player's stood on guard. All aircraft on an airfield are destroyed, where one survived. A vehicle on a service depot is destroyed with it, and a hovering vehicle at a naval yard can move again, where it stood still for the rest of the match.
