---
title: Fire superweapons from a warhead (LaunchSW)
category: feature
release: 0.2.0
targets:
- type: key
  id: LaunchSW
  effect: added
- type: key
  id: LaunchSW.RealLaunch
  effect: added
- type: key
  id: LaunchSW.IgnoreInhibitors
  effect: added
- type: key
  id: LaunchSW.IgnoreDesignators
  effect: added
credit: [MentalHomiega]
---

A warhead in `rulesmd.ini` can set `LaunchSW` to fire superweapons where its projectile bursts. `LaunchSW.RealLaunch=no` fires weapons the house does not own, `LaunchSW.IgnoreInhibitors=yes` fires through enemy inhibitors, and `LaunchSW.IgnoreDesignators=no` requires a designator.
