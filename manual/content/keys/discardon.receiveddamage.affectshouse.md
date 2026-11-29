---
key: DiscardOn.ReceivedDamage.AffectsHouse
summary: "Whose hits count for DiscardOn=receiveddamage, judged from the object's owner."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "all"
---

Takes the Phobos house names: `owner` or `self`, `allies` or `ally`, `enemies` or `enemy`, `neutral`, `team`, `others`, `all` and `none`, which can be combined with commas. A hit without an attacking house always counts. See [Discard conditions](/systems/attached-effect-types/#discard-conditions).
