---
title: Show the power surplus and harvester counters beside the credits (PowerDelta, HarvesterCounter)
category: feature
release: 0.2.0
targets:
- type: key
  id: PowerDelta.Show
  effect: added
- type: key
  id: PowerDelta.ConditionYellow
  effect: added
- type: key
  id: PowerDelta.ConditionRed
  effect: added
- type: key
  id: HarvesterCounter.Show
  effect: added
- type: key
  id: HarvesterCounter.Label
  effect: added
- type: key
  id: HarvesterCounter.ConditionYellow
  effect: added
- type: key
  id: HarvesterCounter.ConditionRed
  effect: added
credit:
- MentalHomiega
---

`PowerDelta.Show=yes` and `HarvesterCounter.Show=yes` in the `[Sidebar]` section of UIMD.INI add a power surplus counter and an active and total harvester counter near the credits, as in Phobos. Both are off by default and the sidebar is unchanged without them.
