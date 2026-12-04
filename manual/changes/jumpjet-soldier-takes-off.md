---
title: Fly Rocketeers on short trips and when they attack
category: fix
release: 0.2.0
targets:
- type: key
  id: HoverAttack
  effect: changed
- type: key
  id: JumpJet
  effect: changed
credit: [MentalHomiega]
---

A Rocketeer or Cosmonaut ordered to move from the ground now takes off for every trip, as in Yuri's Revenge, because its type has `HoverAttack=yes`. Before, it walked any trip shorter than 12 cells that it could walk. A jumpjet soldier with `HoverAttack=no` walks a trip of one cell, and a trip of two or three cells that costs little to walk, and flies anything longer.

A jumpjet soldier now hovers over a free spot of the cell it was sent to, as other soldiers stand, and keeps that cell as its destination. Before, it hovered over the middle of the cell. A move order to the cell the soldier is already on is ignored. A soldier sent into a transport keeps the transport as its destination while it flies there.

A `HoverAttack=yes` object on the ground, such as a Rocketeer or Siege Chopper, now takes off when it is ordered to attack or has a target on guard, wherever it stands. Before, it took off only on ground at the lowest height level.
