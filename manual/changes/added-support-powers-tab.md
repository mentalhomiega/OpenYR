---
title: Add a sidebar tab for superweapons and support powers
category: feature
release: 0.2.0
targets:
- type: key
  id: SupportPowersTab
  effect: added
- type: command
  id: SupportPowersTab
  effect: added
- type: system
  id: sidebar
  effect: changed
credit:
- MentalHomiega
---

The modern sidebar has a fifth tab that holds only superweapons and support powers, so a mission that grants many of them no longer crowds the defense tab. A player turns it off with `SupportPowersTab=no` in `[Options]` or the **Separate tab for support powers** checkbox. A mod or map pack forces it on or off for every player with `SupportPowersTab=yes` or `no` in `[Sidebar]` of UIMD.INI, the rules or a map. The `SupportPowersTab` command shows the tab. The classic sidebar keeps four tabs, with the superweapons on the defense tab. The change is visual only.
