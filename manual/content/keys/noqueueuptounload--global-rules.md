---
key: NoQueueUpToUnload
scope: global-rules
summary: "Whether vehicle transports unload all their passengers in one frame, for types that do not say."
when_omitted:
  kind: value
  value: "no"
---

This Phobos key is the value [`NoQueueUpToUnload`](/keys/noqueueuptounload/#scope-aircrafttype) takes on a vehicle type that does not set it.

```ini title="rulesmd.ini"
[General]
NoQueueUpToUnload=yes
```
