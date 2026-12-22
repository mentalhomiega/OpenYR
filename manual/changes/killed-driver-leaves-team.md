---
title: "Stop a vehicle whose driver was killed"
category: fix
release: 0.2.0
targets:
- type: key
  id: KillDriver
  effect: changed
- type: system
  id: warheads
  effect: changed
- type: mission
  id: TMISSION_KILL_DRIVERS
  effect: changed
credit:
- MentalHomiega
---

A vehicle whose driver is killed now leaves its computer team and any mind control over it, so it stays where it is until someone takes it. Before, it drove on with the team, and one that had been under mind control went back to its first owner when the controller died, even after someone else had taken it.
