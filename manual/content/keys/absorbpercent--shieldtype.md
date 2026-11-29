---
key: AbsorbPercent
scope: shieldtype
summary: "The share of a hit, after the shield armor, that the shield takes."
see_also: ["system:shields", "PassPercent", "Shield.AbsorbPercent"]
when_omitted:
  kind: value
  value: "1.0"
---

The shield takes `AbsorbPercent` times the damage its armor lets through: `0.5` halves it. The rest of the hit is not passed to the object; [`PassPercent`](/keys/passpercent/) sets what the object takes. A warhead's [`Shield.AbsorbPercent`](/keys/shield.absorbpercent/) replaces the value for its hits. See [Taking hits](/systems/shields/#taking-hits).
