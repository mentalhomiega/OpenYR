---
key: PassengerDeletion.SoylentAllowedHouses
scope: aircrafttype
summary: "Whose erased passengers give money, judged from the transport's owner."
see_also: ["system:transports"]
when_omitted:
  kind: value
  value: "enemies"
---

Takes the Phobos house names: `owner` or `self`, `allies` or `ally`, `enemies` or `enemy`, `neutral`, `team`, `others`, `all` and `none`, which can be combined with commas. See [Erasing passengers](/systems/transports/#erasing-passengers).
