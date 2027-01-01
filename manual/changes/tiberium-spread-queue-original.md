---
title: Slow the spread of harvested ore fields as in the original game
category: balance
release: 0.2.0
targets:
- type: key
  id: TiberiumSpreadFix
  effect: added
- type: system
  id: tiberium
  effect: changed
credit:
- MentalHomiega
---

Harvested cells use up spreads of their ore field again by default, as in Yuri's Revenge, so a field that is being mined grows back more slowly and matches bring in less money. Earlier versions dropped such cells from the spread queue. `[General] TiberiumSpreadFix=yes` keeps that behavior, and ore spreads at full speed.
