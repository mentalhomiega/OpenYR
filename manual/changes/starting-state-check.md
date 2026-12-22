---
title: Report a network match that differs when it starts
category: feature
release: 0.2.0
targets:
- type: system
  id: out-of-sync-recovery
  effect: changed
- type: system
  id: network-packet-validation
  effect: changed
credit:
- MentalHomiega
---

The players of a network match now compare what their games hold before the first commands run. A difference, such as a shifted next object ID, another match option or another country, is reported as out of sync at once, and the debug log names each value that differs. The out-of-sync report also lists the match options and the houses as they were at the start.
