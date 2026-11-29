---
key: PrismForwarding.MaxNetworkSize
summary: "The most towers a network may hold besides this firing prism tower, under Ares rules."
see_also: [PrismForwarding, PrismType, "system:prism-towers"]
when_omitted:
  kind: inherited
  note: "[General] PrismSupportMax."
---

`PrismForwarding.MaxNetworkSize` is read from the firing tower only, whatever the members' types say; `-1` lifts the limit. See [Prism networks under Ares rules](/systems/prism-towers/#prism-networks-under-ares-rules). An Ares key.
