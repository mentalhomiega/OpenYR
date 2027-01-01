---
key: Sinkable.SquidGrab
scope: technotype
summary: "Whether a ship sinks when a squid destroys it."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "yes"
---

`Sinkable.SquidGrab` is a Phobos key. With `no` it is removed at once. `[General]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
Sinkable.SquidGrab=no
```
