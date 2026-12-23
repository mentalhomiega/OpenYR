---
title: Send computer units hunting after an EMP under Ares rules
category: fix
release: 0.2.0
targets:
- type: key
  id: EMPAIRecoverMission
  effect: changed
credit: [MentalHomiega]
---

With Ares rules, a computer player's soldiers and vehicles go hunting when an EMP wears off even if `EMPAIRecoverMission` is left out, because `Hunt` is the default of Ares. Before, they kept the mission they had. Stock rules are unchanged.
