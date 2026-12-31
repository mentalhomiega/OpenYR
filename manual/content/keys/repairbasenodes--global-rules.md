---
key: RepairBaseNodes
scope: global-rules
summary: "Whether computer houses in a campaign repair the structures they build, for houses that do not say."
see_also: [IQ, "system:ai-base-building"]
when_omitted:
  kind: value
  value: "no"
---

This Phobos key is the value [`RepairBaseNodes`](/keys/repairbasenodes/#scope-house-per-scenario) takes for a house whose map section does not give one for the difficulty being played.

```ini title="rulesmd.ini or map file"
[Basic]
RepairBaseNodes=yes
```
