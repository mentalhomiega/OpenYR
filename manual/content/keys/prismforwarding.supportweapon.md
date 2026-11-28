---
key: PrismForwarding.SupportWeapon
summary: "The weapon whose range, rest time, sound and beam this prism tower's support beam uses, under Ares rules."
see_also: [PrismForwarding, PrismType, "system:prism-towers"]
when_omitted:
  kind: value
  value: "none"
---

`PrismForwarding.SupportWeapon` names a weapon that is never fired. Its `Range` and `MinimumRange` limit which towers this one may feed, its `ROF` is the rest after supporting, its `Report` plays with the beam, and its laser, electric bolt or radiation beam keys draw the beam. A weapon that is none of the three draws no beam. See [Prism networks under Ares rules](/systems/prism-towers/#prism-networks-under-ares-rules). An Ares key.
