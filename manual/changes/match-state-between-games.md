---
title: Start every game from the same settings, whatever was played before
category: fix
release: 0.2.0
targets:
- type: format
  id: powerups
  effect: changed
- type: key
  id: BridgeDestruction
  effect: changed
- type: key
  id: EMPAIRecoverMission
  effect: changed
- type: key
  id: TiberiumSpreads
  effect: changed
- type: system
  id: out-of-sync-recovery
  effect: changed
credit:
- MentalHomiega
---

A game no longer takes anything from the last one played since the program started. A LAN match could go out of sync when one player had played a skirmish or a mission first: the skirmish's computer players, its superweapon option and the Parallel paths setting reached the match, as did any rule, crate setting or special flag that only the earlier map had set. Destroyable bridges also stay on in a skirmish that follows one with the option off. A skirmish or multiplayer match now starts with every local variable clear that its map gives no starting state.
