---
title: "Deploy only the mobile Siege Choppers of a mixed selection"
category: fix
release: 0.2.0
targets:
- type: key
  id: IsSimpleDeployer
  effect: changed
  scope: unittype
credit:
- MentalHomiega
---

With deployed and mobile `IsSimpleDeployer=yes` vehicles selected together, the Deploy key now deploys the mobile ones and leaves the others deployed, as it already did for soldiers and as in Yuri's Revenge. Before, the two groups swapped states.
