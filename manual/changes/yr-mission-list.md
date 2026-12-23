---
title: List every Yuri's Revenge mission
category: feature
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

New Campaign lists all 14 Yuri's Revenge missions, seven Allied and seven Soviet, so a player can start any of them. Before, it listed the first mission of each side, and the others only in debug mode as testing entries. The added missions are in `ui/yrcampaigns.ini`. Their names, briefings and pictures come from the player's own Yuri's Revenge files. The missions won so far stay won, and each mission leads to the next as before.

A mission that another campaign list already offers is not listed again. A total conversion, or a mod with a mission list of its own, does not get the missions; `[Missions] YurisRevenge=` in its `mod.ini` decides otherwise.
