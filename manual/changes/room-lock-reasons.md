---
title: Say why a control of the room is grayed
category: fix
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
credit: [MentalHomiega]
---

In the skirmish, LAN and CnCNet rooms, the color, team and start boxes of a spectator had no hint, and neither did the team boxes of a mode without teams. Add Computer, Remove, Copy To All and the preset buttons kept their usual hint while grayed, and the options a guest sees did not name the host. The hint of each grayed control now gives the reason, such as "Set by the game mode." or "No free seats.".
