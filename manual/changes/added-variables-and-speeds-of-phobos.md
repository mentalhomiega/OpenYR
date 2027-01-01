---
title: Save map variables and set game speeds from the rules
category: feature
release: 0.2.0
targets:
- type: key
  id: SaveVariablesOnScenarioEnd
  effect: added
- type: key
  id: CustomGS
  effect: added
- type: key
  id: CampaignDefaultGameSpeed
  effect: added
- type: system
  id: phobos-general-keys
  effect: changed
credit: [MentalHomiega]
---

`SaveVariablesOnScenarioEnd=yes` in `[General]` writes the variables of a map to files when it is won or lost. `CustomGS=yes` with the `CustomGS0` to `CustomGS6` keys makes the frames of a game speed take turns between two lengths in a game without other players. `CampaignDefaultGameSpeed` in the `[Phobos]` section of the settings file starts every campaign mission at that speed.
