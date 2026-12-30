---
title: Add the debug log of the run to a crash or freeze report
category: fix
release: 0.2.0
targets:
- type: system
  id: out-of-sync-recovery
  effect: changed
credit: [MentalHomiega]
---

A crash or freeze report offered at the next start held only the files of its folder. It now also holds the `DEBUG_*.LOG` of the run the crash or freeze happened in. Of a long log, the report takes the end.
