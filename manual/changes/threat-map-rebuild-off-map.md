---
title: Leave passengers out of a rebuilt threat map
category: fix
release: 0.2.0
targets:
- type: system
  id: base-attacked
  effect: changed
credit: [MentalHomiega]
---

A change of alliance rebuilds each affected house's threat map, and the rebuild counted objects that were off the map, such as a passenger at the cell it had boarded from. Computer players could then treat empty ground as defended. The rebuild now counts only live objects on the map, as Yuri's Revenge does. [The threat map](/systems/base-attacked/) gives the rule.
