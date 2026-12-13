---
title: Run the Ares team script lines 65 to 67
category: feature
release: 0.2.0
targets:
- type: mission
  id: TMISSION_AUXILIARY_POWER
  effect: changed
- type: mission
  id: TMISSION_KILL_DRIVERS
  effect: changed
- type: mission
  id: TMISSION_TAKE_VEHICLES
  effect: changed
credit: [MentalHomiega]
---

A team that reaches Ares's script lines 65 to 67 now acts on them and takes the next line. Auxiliary power (65) adds the line's parameter to the permanent power of the team's house. Kill drivers (66) takes the drivers of the team's vehicles and gives the vehicles to Special, as the Kill Drivers Of trigger action does. Take vehicles (67) sends each vehicle thief or `CanDrive` soldier of the team after the nearest enemy vehicle it can take. Before, a team stayed on these lines for good.
