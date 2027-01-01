---
title: Drop a Tiberium cell that can no longer spread with TiberiumSpreadFix
category: fix
release: 0.2.0
targets:
- type: key
  id: TiberiumSpreadFix
  effect: changed
- type: system
  id: tiberium
  effect: changed
credit:
- ZivDero
---

With `[General] TiberiumSpreadFix=yes`, a queued Tiberium cell that cannot spread when its turn comes is dropped from the spread queue, at no cost to the pass. This covers a cell whose Tiberium is gone or has been harvested too low, and a cell with an object standing on it. Without the key, which is the default, the original rule of Yuri's Revenge holds: when neighboring cells could take Tiberium, such a cell uses up one of the pass's spreads, and goes back to the head of the queue when there are two or more of them. A handful of harvested cells can then use up the spreads of every pass and make that Tiberium type look as though it had stopped spreading.
