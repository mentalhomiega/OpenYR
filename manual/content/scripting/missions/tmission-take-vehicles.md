---
type: mission
id: TMISSION_TAKE_VEHICLES
title: Take vehicles
summary: Sends each soldier of the team that can take a vehicle after the nearest enemy vehicle it can take.
valid_values:
  - The line has no parameter. Write `0`.
caveats:
  - This is an Ares line, number 67.
  - A soldier qualifies with `VehicleThief=yes` (the vehicle type must allow it) or with `CanDrive=yes` when the vehicle's owner can be driven from. Each soldier gets a vehicle of its own, and a vehicle that an ally owns is never chosen.
  - The soldier leaves the team on a capture order. Soldiers that find no vehicle stay in the team, and the team takes the next line on the same turn.
related:
  - type: system
    id: ai-team-execution
  - type: key
    id: VehicleThief
  - type: key
    id: CanDrive
---

```ini title="AI.INI, AIFS.INI, or map file"
[HijackScript] ; defined under [ScriptTypes]
Name=Take vehicles
0=67,0 ; each thief heads for the nearest enemy vehicle
```
