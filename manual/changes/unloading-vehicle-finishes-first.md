---
title: Let a vehicle finish unloading when it leaves its team
category: fix
release: 0.2.0
targets:
- type: system
  id: transports
  effect: changed
credit: [MentalHomiega]
---

A transport that left its team while it was unloading went to the `Guard` mission at once and kept the passengers that were still aboard. This happened, for example, when an EMP warhead stunned it. As in gamemd, a vehicle on the `Unload` mission now finishes unloading first.
