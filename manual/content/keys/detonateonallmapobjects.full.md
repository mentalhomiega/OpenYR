---
key: DetonateOnAllMapObjects.Full
summary: "Whether the shot bursts on each object as if it was fired at it."
see_also: [DetonateOnAllMapObjects, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "yes"
---

`DetonateOnAllMapObjects.Full` is a Phobos key. With `no` it only deals its area damage.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DetonateOnAllMapObjects.Full=no
```
