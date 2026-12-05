---
key: BuildingProductionQueue
summary: "With yes, structures can be queued behind the one under construction, as units are."
see_also: [MaximumQueuedObjects, "system:sidebar"]
when_omitted:
  kind: value
  value: "no"
---

`BuildingProductionQueue` is a Phobos key in `[General]`. A click on a structure cameo while another structure of the same strip is under construction is normally refused. With `yes`, the structure joins the queue instead, as a unit does, up to [`MaximumQueuedObjects`](/keys/maximumqueuedobjects/). A finished structure waits for its placement: the next queued one starts only once the player has placed it. A right-click on a queued cameo takes one out of the queue.

```ini title="rulesmd.ini"
[General]
BuildingProductionQueue=yes
```
