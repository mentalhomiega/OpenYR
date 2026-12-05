---
key: PassPercent
scope: shieldtype
summary: "The share of a hit's damage before armor that reaches the object while the shield is up."
see_also: ["system:shields", "AbsorbPercent", "Shield.PassPercent"]
when_omitted:
  kind: value
  value: "0.0"
---

The object behind an active shield takes `PassPercent` times the hit's damage, before any armor, and its own armor then applies as usual. The shield still takes its own share. A warhead's [`Shield.PassPercent`](/keys/shield.passpercent/) replaces the value for its hits. See [Taking hits](/systems/shields/#taking-hits).
