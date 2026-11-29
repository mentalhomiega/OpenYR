---
key: ReceivedDamage.Maximum
scope: shieldtype
summary: "The most damage the shield takes from one hit."
see_also: ["system:shields", "ReceivedDamage.Minimum"]
when_omitted:
  kind: value
  value: "2147483647"
---

The shield's damage from a hit, after its armor and [`AbsorbPercent`](/keys/absorbpercent/), is held to at most this value. A warhead's [`Shield.ReceivedDamage.Maximum`](/keys/shield.receiveddamage.maximum/) replaces it. A hit held below the shield's strength does not break it, so nothing is passed on beyond [`PassPercent`](/keys/passpercent/). See [Taking hits](/systems/shields/#taking-hits).
