---
key: PassengerDeletion.Rate.SizeMultiply
scope: aircrafttype
summary: "With yes, PassengerDeletion.Rate is multiplied by the passenger's Size."
see_also: ["system:transports"]
when_omitted:
  kind: value
  value: "yes"
---

A passenger with a `Size` of 1 or less takes the plain [`PassengerDeletion.Rate`](/keys/passengerdeletion.rate/). See [Erasing passengers](/systems/transports/#erasing-passengers).
