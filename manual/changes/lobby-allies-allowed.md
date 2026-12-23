---
title: Allow alliances in LAN and online rooms by default and give the Modern scheme a key
category: feature
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit: [MentalHomiega]
---

A hosted LAN or online room now starts with **Allies allowed** ticked, unless the rules set `AllyChangeAllowed=no` in `[MultiplayerDialogSettings]`. Yuri's Revenge starts its room from `AlliesAllowed`, which its rules set to no; a skirmish still follows that entry. The Modern control scheme now binds [`ToggleAlliance`](/commands/togglealliance/) to J. A keyboard file of an earlier version gains the key when it does not name the command and no other command holds J.
