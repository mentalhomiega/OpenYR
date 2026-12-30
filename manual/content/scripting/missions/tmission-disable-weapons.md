---
type: mission
id: TMISSION_DISABLE_WEAPONS
title: Disable weapons
summary: Keeps the team's members from firing for a number of frames.
valid_values:
  - The parameter is a number of frames. `0` lets the members fire again at once.
caveats:
  - This is an Ares line, number 70.
  - The members keep their targets and may still move. The team takes the next line on the same turn.
related:
  - type: system
    id: ai-team-execution
  - type: key
    id: DisableWeapons.Duration
---

```ini title="AIMD.INI or map file"
[MyCeasefireScript] ; defined under [ScriptTypes]
Name=Hold fire on the way
0=70,300 ; no member fires for 300 frames
1=3,12   ; the team moves to waypoint 12 meanwhile
```
