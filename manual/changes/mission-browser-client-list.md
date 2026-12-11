---
title: Mission browser follows a mod's client mission list
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

The mission browser groups and orders the missions by the CnCNet client's mission list when the active mod has one, such as Mental Omega's `INI\BattleClient.ini`, and shows the list's names and long descriptions. `List=` under `[Missions]` in `mod.ini` names the file, or `no` turns the list off.
