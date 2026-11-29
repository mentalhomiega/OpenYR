---
key: PrismForwarding
summary: "What this structure does in a prism network under Ares rules: yes, no, forward or attack."
see_also: [PrismType, PrismForwarding.Targets, "system:prism-towers"]
when_omitted:
  kind: computed
  note: "yes for the [General] PrismType structure, no for every other one."
---

`PrismForwarding` sets the structure's role in a [prism network](/systems/prism-towers/#prism-networks-under-ares-rules) when the rules declare `[ArmorTypes]`: `yes` supports other towers and fires with support, `forward` only supports, `attack` only fires, and `no` takes no part. Any other value keeps the default. Without Ares rules only the `PrismType` structure takes part, as [Recruiting support](/systems/prism-towers/#recruiting-support) describes. An Ares key.
