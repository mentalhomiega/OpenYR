---
key: Power
scope: technotype
summary: "The power a unit makes, or uses with a negative number, when `[General]` has `UnitPowerDrain=yes`."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "0"
---

`Power` is a Phobos key.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
Power=20
```
