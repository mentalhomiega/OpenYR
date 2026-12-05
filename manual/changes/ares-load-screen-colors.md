---
title: Pick Ares loading screen text colors for Yuri and by mission
category: feature
release: 0.2.0
targets:
- type: system
  id: loading-screens
  effect: changed
- type: format
  id: missionmd-ini
  effect: changed
- type: key
  id: LoadScreenText.Color
  effect: changed
credit: [MentalHomiega]
---

In Ares rules, Yuri's side prints its loading text in `YuriLoad`, campaign missions take their text color from their name, and a mission can set its own with `LoadScreenText.Color`.
