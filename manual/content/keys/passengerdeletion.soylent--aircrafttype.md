---
key: PassengerDeletion.Soylent
scope: aircrafttype
summary: "With yes, the transport's owner gets money for each erased passenger."
see_also: ["system:transports"]
when_omitted:
  kind: value
  value: "no"
---

The money is the passenger's `Soylent`, or without it its price for its own owner, with country and factory changes but no sell-back cut. The passenger's own passengers and a parasite inside it add theirs. [`PassengerDeletion.SoylentMultiplier`](/keys/passengerdeletion.soylentmultiplier/) scales each part, and [`PassengerDeletion.SoylentAllowedHouses`](/keys/passengerdeletion.soylentallowedhouses/) decides whose passengers pay. See [Erasing passengers](/systems/transports/#erasing-passengers).
