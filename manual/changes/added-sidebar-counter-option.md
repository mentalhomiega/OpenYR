---
title: Show the sidebar counters by a player option, or force them from a mod
category: feature
release: 0.2.0
targets:
- type: key
  id: ShowSidebarCounters
  effect: added
- type: key
  id: PowerDelta.Force
  effect: added
- type: key
  id: HarvesterCounter.Force
  effect: added
- type: key
  id: PowerDelta.Show
  effect: changed
- type: key
  id: HarvesterCounter.Show
  effect: changed
credit:
- MentalHomiega
---

The power surplus and harvester counters are off by default. A player turns them on with `ShowSidebarCounters` or the **Show power and harvester counters** checkbox in the game controls dialog. A mod or map pack shows them for every player with `PowerDelta.Force=yes` and `HarvesterCounter.Force=yes` in `[Sidebar]` of UIMD.INI, the rules or a map.

`PowerDelta.Show` and `HarvesterCounter.Show` no longer show a counter by themselves; they allow it for a player who turned the option on, and `no` hides it. This differs from Phobos, where `Show=yes` shows the counter for everyone, and a mod that relied on that adds the matching `Force` key. The change is visual only.
