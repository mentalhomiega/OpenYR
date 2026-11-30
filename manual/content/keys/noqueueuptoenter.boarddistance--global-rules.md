---
key: NoQueueUpToEnter.BoardDistance
scope: global-rules
summary: "The board distance, in leptons, of transports that do not set one."
when_omitted:
  kind: value
  value: "384"
---

This Phobos key is the value [`NoQueueUpToEnter.BoardDistance`](/keys/noqueueuptoenter.boarddistance/#scope-aircrafttype) takes on a vehicle type that does not set it.

```ini title="rulesmd.ini"
[General]
NoQueueUpToEnter=yes
NoQueueUpToEnter.BoardDistance=512
```
