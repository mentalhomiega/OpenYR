---
title: Read the briefing, score and next mission keys of Phobos
category: feature
release: 0.2.0
targets:
- type: key
  id: ShowBriefing
  effect: added
- type: key
  id: BriefingTheme
  effect: added
- type: key
  id: ShowBriefingResumeButtonLabel
  effect: added
- type: key
  id: ShowBriefingResumeButtonStatusLabel
  effect: added
- type: format
  id: missionmd-ini
  effect: changed
- type: key
  id: AltNextScenario
  effect: changed
- type: key
  id: SkipMapSelect
  effect: changed
- type: key
  id: MCVRedeploys
  scope: scenario
  effect: added
credit: [MentalHomiega]
---

A campaign mission can open with the page of its briefing: `ShowBriefing=yes` in the map's `[Basic]` section or in its section of `MISSIONMD.INI` asks for it, `BriefingTheme` names its music, and a setting on the Debug page leaves it out. The mission's section can also hold the par times and the texts of the score screen, as `Ranking.ParTimeEasy` and the others, which go before those of the map's `[Ranking]` section. `[Defaults]` in the same file gives the loading picture, its palette and the place of its text for the missions that name none.

A map variable named `<Alternate Next Scenario>` leads to `AltNextScenario` when it is above zero, and a next mission that no stage of `MAPSELMD.INI` offers is now loaded by its name. Before, the game stopped there with a message. `MCVRedeploys=yes` in the map's `[Basic]` section lets a construction yard move in a campaign mission.
