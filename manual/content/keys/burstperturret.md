---
key: BurstPerTurret
summary: "The shots of a burst each turret fires before the next one goes on."
see_also: ["system:object-drawing"]
when_omitted:
  kind: value
  value: "0"
---

`BurstPerTurret` is a Phobos key. With `0` all shots come from the vehicle's own turret.

```ini title="artmd.ini"
[MYUNIT]
BurstPerTurret=2
```
