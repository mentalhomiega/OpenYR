---
key: NoQueueUpToEnter
scope: global-rules
summary: "Whether passengers board vehicle transports as soon as they are close, for types that do not say."
when_omitted:
  kind: value
  value: "no"
---

This Phobos key is the value [`NoQueueUpToEnter`](/keys/noqueueuptoenter/#scope-aircrafttype) takes on a vehicle type that does not set it.

```ini title="rulesmd.ini"
[General]
NoQueueUpToEnter=yes
```
