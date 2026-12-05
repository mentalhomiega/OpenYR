---
key: PrismForwarding.ChargeDelay
summary: "The frames each link of a prism network waits before it charges, so the farthest towers start first, under Ares rules."
see_also: [PrismForwarding, PrismType, "system:prism-towers"]
when_omitted:
  kind: value
  value: "1"
---

`PrismForwarding.ChargeDelay` staggers the charges of a network; a value below `1` counts as `1`. The firing tower reads its own value, and each member its own. See [Prism networks under Ares rules](/systems/prism-towers/#prism-networks-under-ares-rules). An Ares key.
