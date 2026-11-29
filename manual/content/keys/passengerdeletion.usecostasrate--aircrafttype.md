---
key: PassengerDeletion.UseCostAsRate
scope: aircrafttype
summary: "With yes, a passenger takes as many frames to erase as its Cost."
see_also: ["system:transports"]
when_omitted:
  kind: value
  value: "no"
---

The time is the passenger type's `Cost`, without country or factory changes, times [`PassengerDeletion.CostMultiplier`](/keys/passengerdeletion.costmultiplier/) and capped by [`PassengerDeletion.CostRateCap`](/keys/passengerdeletion.costratecap/). It also turns erasing on when `PassengerDeletion.Rate` is 0. See [Erasing passengers](/systems/transports/#erasing-passengers).
