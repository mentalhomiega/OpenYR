---
type: mission
id: TMISSION_KILL_DRIVERS
title: Kill drivers
summary: Kills the drivers of the team's vehicles and gives the vehicles to the country Special.
valid_values:
  - The line has no parameter. Write `0`.
caveats:
  - This is an Ares line, number 66.
  - A vehicle whose type has `ProtectedDriver=yes`, or that stands under the Iron Curtain or a force shield, is left as it was. The rule is the one the [Kill Drivers Of](/mapping/actions/taction-kill-drivers-of/) trigger action follows.
  - The team takes the next line on the same turn. The vehicles leave the team with their house.
related:
  - type: system
    id: ai-team-execution
  - type: action
    id: TACTION_KILL_DRIVERS_OF
---

```ini title="AI.INI, AIFS.INI, or map file"
[DriverScript] ; defined under [ScriptTypes]
Name=Empty the vehicles
0=66,0 ; the drivers of every vehicle in the team die
```
