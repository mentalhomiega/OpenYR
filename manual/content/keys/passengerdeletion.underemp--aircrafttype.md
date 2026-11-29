---
key: PassengerDeletion.UnderEMP
scope: aircrafttype
summary: "With yes, the transport keeps erasing passengers while an EMP disables it or it is deactivated."
see_also: ["system:transports"]
when_omitted:
  kind: value
  value: "no"
---

With `no`, the countdown waits while the transport is disabled. It always waits while the transport is out of the map, for example inside another transport. See [Erasing passengers](/systems/transports/#erasing-passengers).
