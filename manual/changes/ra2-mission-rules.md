---
title: Play the Red Alert 2 missions by the rules they were made for
category: fix
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

A mission of a campaign whose `Scenario=` has the `RA2->` prefix now gets the changes in `ui/ra2rules.ini` over Yuri's Revenge's rules, before the rules of its own map:

- The map's `[MultiSpecial]` sets the nuclear missile. Allied 11 and 12 give 20 minutes to the first missile where they had 10, Allied 5 gives 5, and Allied 4 and 5 show no countdown.
- The Grizzly, the Rhino and the Tesla Tank build in their plain time.
- The player is not offered what Red Alert 2 does not have, such as Yuri's Engineer and the Guardian GI.
- The Chrono Ivan and the Psi Commando ask for one stolen technology again, so Soviet 9 can train the Chrono Ivan. Soviet 11 and 12 can build the Psychic Sensor, and Soviet 12 the Cloning Vats and Yuri.
- A deployed GI, the Prism Tower and the Tesla Coil deal the damage and fire at the rate of Red Alert 2's rules.
- The Battle Labs and the Radar Tower give no Force Shield and no Spy Plane.

The values of Red Alert 2 are read from the player's own `RULES.INI`, and none of them depends on the difficulty. Yuri's Revenge missions, skirmish and multiplayer matches keep their rules.
