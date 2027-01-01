---
title: Add the crash options of Phobos and list destinations in out-of-sync reports
category: feature
release: 0.2.0
targets:
- type: using
  id: crash-reports
  effect: changed
- type: using
  id: out-of-sync-reports
  effect: changed
credit: [MentalHomiega]
---

The launch option `-FullCrashDump` makes the minidump of a crash hold the whole address space, and `-ExceptionHandler=no` leaves a crash to Windows. An out-of-sync report lists the newest destinations given to units beside the targets and missions.
