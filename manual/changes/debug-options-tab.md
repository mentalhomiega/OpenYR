---
title: Move testing settings to a Debug tab
category: internal
release: 0.2.0
targets:
- type: key
  id: ShowDefenceRange
  effect: changed
- type: key
  id: CombatSelectionFirst
  effect: changed
- type: key
  id: FlatPlacementGrid
  effect: changed
- type: key
  id: SupportPowersTab
  effect: changed
- type: key
  id: CameoLabelPlates
  effect: changed
- type: key
  id: SidebarSorting
  effect: changed
- type: key
  id: ClassicGameSpeeds
  effect: changed
- type: key
  id: MenuBattle
  effect: changed
- type: key
  id: SoundMix
  effect: changed
credit:
- MentalHomiega
---

Nine settings meant for testing moved from the Game, Display and Audio pages to a Debug tab of the settings. The tab shows only while Debug mode is on and appears as soon as the switch is ticked. The settings keep the values stored in `RA2MD.INI` while the tab is hidden, and Reset to defaults still resets them.
