---
key: ReceivedDamage.Minimum
scope: shieldtype
summary: "The least damage the shield takes from one hit."
see_also: ["system:shields", "ReceivedDamage.Maximum"]
when_omitted:
  kind: value
  value: "-2147483648"
---

The shield's damage from a hit, after its armor and [`AbsorbPercent`](/keys/absorbpercent/), is raised to at least this value. A positive value makes every hit cost the shield something, even one its armor stops. A warhead's [`Shield.ReceivedDamage.Minimum`](/keys/shield.receiveddamage.minimum/) replaces it. The damage left over when the shield breaks is worked out from the damage before this limit. See [Taking hits](/systems/shields/#taking-hits).
