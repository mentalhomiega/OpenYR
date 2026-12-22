---
title: "Refuse the Deploy key while a soldier's weapon reloads"
category: fix
release: 0.2.0
targets:
- type: key
  id: UndeployDelay
  effect: changed
credit:
- MentalHomiega
---

The Deploy key no longer deploys a soldier with an `UndeployDelay` of zero or more while its weapon reloads or while it is dug in or packing up, as in Yuri's Revenge. Before, a Yuri Clone that had just taken over a unit deployed without a psychic wave.
