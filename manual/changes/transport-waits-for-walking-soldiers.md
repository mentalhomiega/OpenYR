---
title: Keep a transport in place while a soldier walks past a wall or cliff to it
category: fix
release: 0.2.0
targets:
- type: system
  id: transports
  effect: changed
credit: [MentalHomiega]
---

A standing vehicle transport drives to a passenger that cannot reach it on foot. We judged that by the cell under the soldier at that moment, and a soldier on a diagonal step crosses the corner of a cell that may hold a wall or a cliff. The transport then left, the two passed each other, and nobody boarded. We now compare the last cells both arrived on, as Yuri's Revenge does. A soldier that came down by parachute has no such cell yet, so we use the one it stands on. In Mental Omega this kept the colonels of Brothers in Arms from boarding their truck.
