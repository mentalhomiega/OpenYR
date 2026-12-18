---
title: List a campaign mission whose section is misnamed
category: fix
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit: [MentalHomiega]
---

A mission that `[Battles]` lists without a section of the same name now takes its settings from an unlisted section whose `Scenario=` names the mission's map. Before, such a mission was left out of the campaign list, as Mental Omega's Soviet mission 23, Fatal Impact, was.
