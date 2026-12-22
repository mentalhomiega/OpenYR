---
title: Count both forms of a deploying vehicle toward BuildLimit
category: fix
release: 0.2.0
targets:
- type: key
  id: BuildLimit
  effect: changed
- type: system
  id: production
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, a positive [`BuildLimit`](/keys/buildlimit/) of a vehicle also counts the structures it deploys into, and that of a structure the vehicles it undeploys into, as in Ares. A limited vehicle can no longer be built again while the first one is deployed.
