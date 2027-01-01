---
title: Teleporting soldiers no longer land on the same spot
category: fix
release: 0.2.0
targets:
- type: key
  id: Teleporter
  effect: changed
credit:
- MentalHomiega
---

Chrono Legionnaires and other teleporting soldiers that were ordered to one cell landed on top of each other. A jump now reserves its landing spot when it is ordered, as in Yuri's Revenge, and a soldier that has landed holds its spot until it leaves or dies. On a bridge the spots of the deck count.

A soldier sent to a cell that others fill now lands on the nearest free spot around it, in the zone the soldier stands in, and stays where it is when it already stands as near. Yuri's Revenge drops that order.
