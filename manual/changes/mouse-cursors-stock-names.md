---
title: Let [MouseCursors] replace the stock pointers
category: fix
release: 0.2.0
targets:
- type: system
  id: superweapons
  effect: changed
- type: key
  id: Cursor.Attack
  effect: changed
- type: key
  id: Cursor.AttackOutOfRange
  effect: changed
credit:
- MentalHomiega
---

An entry of `[MouseCursors]` that has the name of a stock pointer, such as `Nuke` or `Enter`, now replaces that pointer everywhere, as in Ares. It used to apply only where a key names it. `Default`, the plain pointer, cannot be replaced.

The names follow the Ares list of the original cursors, so `MoveN`, `Demolish`, `AttackMove`, `InfantryAbsorb`, `GIDeploy` and the others it holds are known. `Attack` and `AttackOutOfRange` no longer stand for each other's pointer, and `Repair` and `EngineerRepair` give the two repair pointers.
