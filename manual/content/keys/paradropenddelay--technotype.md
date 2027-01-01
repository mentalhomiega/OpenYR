---
key: ParadropEndDelay
scope: technotype
summary: "The frames the plane flies on after the last paratrooper."
see_also: ["system:aircraft-keys"]
when_omitted:
  kind: value
  value: "5"
---

`ParadropEndDelay` is a Phobos key. `[General]` has the default. Below zero, the plane flies straight on until it is off the map.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
ParadropEndDelay=-1
```
