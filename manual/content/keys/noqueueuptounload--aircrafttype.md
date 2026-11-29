---
key: NoQueueUpToUnload
scope: aircrafttype
summary: "A vehicle transport of this type unloads all its passengers in one frame."
when_omitted:
  kind: value
  value: "the [General] value"
---

`NoQueueUpToUnload` is a Phobos key for a vehicle with passenger seats. With `yes`, an unload order puts every passenger out in the same frame, each on the next free cell around the transport, instead of one passenger every few frames. A passenger that finds no free cell stays aboard and ends the unloading. The unload sound plays once, after the last passenger is out, if any left. Structures are not affected.

```ini title="rulesmd.ini"
[MyAPC] ; example VehicleType
NoQueueUpToUnload=yes
```
