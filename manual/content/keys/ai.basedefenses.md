---
key: AI.BaseDefenses
summary: The base defenses a computer house of this side may build, in place of the [AI] list for the side's place in [Sides].
see_also: [AI.BaseDefenseCounts, AlliedBaseDefenses, SovietBaseDefenses, ThirdBaseDefenses, "system:ai-base-building"]
when_omitted:
  kind: computed
  note: "[AI] AlliedBaseDefenses for the first side in [Sides], SovietBaseDefenses for the second and ThirdBaseDefenses for any other."
---

`AI.BaseDefenses` is an Ares key in a side's section. It lists the BuildingTypes the defense planner of a computer house whose own country is on this side chooses from, as [Base defenses](/systems/ai-base-building/#base-defenses) describes. An empty list leaves the `[AI]` list in use.

```ini title="rulesmd.ini"
[Nod] ; example side
AI.BaseDefenses=NAFLAK,NALASR
```
