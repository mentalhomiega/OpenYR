---
key: NoQueueUpToEnter
scope: aircrafttype
summary: "Soldiers and vehicles board a vehicle transport of this type as soon as they come close to it."
when_omitted:
  kind: value
  value: "the [General] value"
---

`NoQueueUpToEnter` is a Phobos key for a vehicle with passenger seats. A soldier or vehicle ordered into the transport boards as soon as it is within the transport's board distance ([`NoQueueUpToEnter.BoardDistance`](/keys/noqueueuptoenter.boarddistance/#scope-aircrafttype)) and at the same height, instead of walking onto its cell and waiting its turn on the radio. A passenger ordered in with no path of its own is sent toward the transport. The usual refusals still apply: the passenger must be an ally, fit by size and room, and not be mind controlled or hold units under mind control, and a transport on water takes nobody unless [`AmphibiousEnter`](/keys/amphibiousenter/#scope-aircrafttype) is on.

```ini title="rulesmd.ini"
[MyAPC] ; example VehicleType
NoQueueUpToEnter=yes
```
