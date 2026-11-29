---
key: HarvesterScanAfterUnload
scope: global-rules
summary: "Whether harvesters look for nearer ore after unloading, for types that do not say."
see_also: ["Harvester"]
when_omitted:
  kind: value
  value: "no"
---

This Phobos key is the value [`HarvesterScanAfterUnload`](/keys/harvesterscanafterunload/#scope-unittype) takes on a vehicle type that does not set it.

```ini title="rulesmd.ini"
[General]
HarvesterScanAfterUnload=yes
```
