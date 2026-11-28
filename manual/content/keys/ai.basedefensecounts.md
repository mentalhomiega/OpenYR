---
key: AI.BaseDefenseCounts
summary: How many base defenses a computer house of this side plans, per difficulty slot, in place of the [General] count list.
see_also: [AI.BaseDefenses, AlliedBaseDefenseCounts, SovietBaseDefenseCounts, ThirdBaseDefenseCounts, "system:ai-base-building"]
when_omitted:
  kind: computed
  note: "[General] AlliedBaseDefenseCounts for the first side in [Sides], SovietBaseDefenseCounts for the second and ThirdBaseDefenseCounts for the third; none for any other."
---

`AI.BaseDefenseCounts` is an Ares key in a side's section: a list of whole numbers, one for each [difficulty slot](/systems/difficulty/#from-the-setting-to-a-slot), as [`SovietBaseDefenseCounts`](/keys/sovietbasedefensecounts/) is. A computer house whose own country is on this side plans that many base defense placeholders and the rest of [the counted plan](/systems/ai-base-building/#the-counted-plan). The list also works for a fourth or later side, which has no `[General]` list. An empty list leaves the `[General]` list in use.

```ini title="rulesmd.ini"
[Nod] ; example side
AI.BaseDefenseCounts=0,0,0 ; plans no base defenses at any difficulty
```
