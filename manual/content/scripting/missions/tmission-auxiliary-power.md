---
type: mission
id: TMISSION_AUXILIARY_POWER
title: Auxiliary power
summary: Adds the parameter to the permanent power of the team's house.
valid_values:
  - The parameter is a whole number of power units. A negative number drains power.
caveats:
  - This is an Ares line, number 65.
  - The power is permanent and repeated lines add up, as the [Auxiliary Power](/mapping/actions/taction-auxiliary-power/) trigger action does. The team takes the next line on the same turn.
related:
  - type: system
    id: ai-team-execution
  - type: action
    id: TACTION_AUXILIARY_POWER
---

```ini title="AI.INI, AIFS.INI, or map file"
[PowerScript] ; defined under [ScriptTypes]
Name=Add power
0=65,200 ; the house gains 200 power for good
```
