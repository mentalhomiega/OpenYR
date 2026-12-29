---
type: mission
id: TMISSION_SONAR_REVEAL
title: Sonar reveal
summary: Decloaks the team's members and keeps them from cloaking for a number of frames.
valid_values:
  - The parameter is a number of frames. `0` lets the members cloak again at once.
caveats:
  - This is an Ares line, number 69.
  - A member that already waits longer before it may cloak keeps its longer wait. The team takes the next line on the same turn.
related:
  - type: system
    id: ai-team-execution
  - type: key
    id: Sonar.Duration
---

```ini title="AIMD.INI or map file"
[MyRevealScript] ; defined under [ScriptTypes]
Name=Show the team
0=69,300 ; no member can cloak for 300 frames
```
