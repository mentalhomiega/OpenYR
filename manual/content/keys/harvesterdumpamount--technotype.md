---
key: HarvesterDumpAmount
scope: technotype
summary: "How much ore a harvester unloads at a time."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "0"
---

`HarvesterDumpAmount` is a Phobos key. Zero is all of one kind. `[General]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
HarvesterDumpAmount=3
```
