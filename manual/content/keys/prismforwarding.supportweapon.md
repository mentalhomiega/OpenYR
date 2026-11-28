---
key: PrismForwarding.SupportWeapon
summary: "The weapon whose range, rest time, sound and laser this prism tower's support beam uses, under Ares rules."
see_also: [PrismForwarding, PrismType, "system:prism-towers"]
when_omitted:
  kind: value
  value: "none"
---

`PrismForwarding.SupportWeapon` names a weapon that is never fired. Its `Range` and `MinimumRange` limit which towers this one may feed, its `ROF` is the rest after supporting, its `Report` plays with the beam, and its laser keys draw the beam. Only a laser beam is drawn; an electric bolt or radiation beam support weapon draws nothing. See [Prism networks under Ares rules](/systems/prism-towers/#prism-networks-under-ares-rules). An Ares key.
