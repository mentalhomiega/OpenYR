---
key: PassengerDeletion.AllowedHouses
scope: aircrafttype
summary: "Whose passengers the transport erases, judged from the transport's owner."
see_also: ["system:transports"]
when_omitted:
  kind: value
  value: "all"
---

Takes the Phobos house names: `owner` or `self`, `allies` or `ally`, `enemies` or `enemy`, `neutral`, `team`, `others`, `all` and `none`, which can be combined with commas. A passenger the list leaves out stays aboard, and the countdown stops while no passenger is allowed. See [Erasing passengers](/systems/transports/#erasing-passengers).
