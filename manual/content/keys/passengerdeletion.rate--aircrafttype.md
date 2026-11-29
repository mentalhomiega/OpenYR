---
key: PassengerDeletion.Rate
scope: aircrafttype
summary: "The frames the transport takes to erase one passenger; 0 erases none."
see_also: ["system:transports", "PassengerDeletion.UseCostAsRate"]
when_omitted:
  kind: value
  value: "0"
---

A value above 0 makes the transport erase its passengers one at a time, the one that entered first going first. [`PassengerDeletion.Rate.SizeMultiply`](/keys/passengerdeletion.rate.sizemultiply/) multiplies it by the passenger's `Size`, and [`PassengerDeletion.UseCostAsRate`](/keys/passengerdeletion.usecostasrate/) replaces it. See [Erasing passengers](/systems/transports/#erasing-passengers).
