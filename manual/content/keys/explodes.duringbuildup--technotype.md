---
key: Explodes.DuringBuildup
scope: technotype
summary: "Whether a structure with `Explodes=yes` also explodes while it is built up or sold."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "yes"
---

`Explodes.DuringBuildup` is a Phobos key. `[General]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
Explodes.DuringBuildup=no
```
