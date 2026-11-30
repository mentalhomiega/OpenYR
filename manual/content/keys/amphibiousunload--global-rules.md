---
key: AmphibiousUnload
scope: global-rules
summary: "Whether vehicle transports unload onto cells their passengers' speed type can cross, for types that do not say."
when_omitted:
  kind: value
  value: "no"
---

This Phobos key is the value [`AmphibiousUnload`](/keys/amphibiousunload/#scope-aircrafttype) takes on a vehicle type that does not set it.

```ini title="rulesmd.ini"
[General]
AmphibiousUnload=yes
```
