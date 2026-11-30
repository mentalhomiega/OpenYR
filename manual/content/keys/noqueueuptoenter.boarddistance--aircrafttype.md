---
key: NoQueueUpToEnter.BoardDistance
scope: aircrafttype
summary: "How close, in leptons, a passenger has to be to board this transport at once when NoQueueUpToEnter is on."
when_omitted:
  kind: value
  value: "the [General] value"
---

`NoQueueUpToEnter.BoardDistance` is a Phobos key for a vehicle with passenger seats. A passenger boards when both its horizontal offsets from the transport are smaller than this distance, so the area is a square, and its height differs from the transport's by less than one level. A cell is 256 leptons. A value that is too small can leave passengers blocked by other units short of the distance, and they keep trying to get closer. The key has no effect unless [`NoQueueUpToEnter`](/keys/noqueueuptoenter/#scope-aircrafttype) is on for the transport.

```ini title="rulesmd.ini"
[MyAPC] ; example VehicleType
NoQueueUpToEnter=yes
NoQueueUpToEnter.BoardDistance=512
```
