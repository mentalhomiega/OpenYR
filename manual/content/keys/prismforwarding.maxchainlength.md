---
key: PrismForwarding.MaxChainLength
summary: "How many links from the firing tower this prism tower may be and still take feeders, under Ares rules."
see_also: [PrismForwarding, PrismType, "system:prism-towers"]
when_omitted:
  kind: value
  value: "1"
---

`PrismForwarding.MaxChainLength` lets a tower take feeders only while it is fewer than this many links from the firing tower. With `1` only the firing tower takes feeders, as in the stock network; `-1` lifts the limit. See [Prism networks under Ares rules](/systems/prism-towers/#prism-networks-under-ares-rules). An Ares key.
