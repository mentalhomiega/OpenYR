---
key: OpenTopped.IgnoreRangefinding
scope: global-rules
summary: "Whether open-topped transports keep their own weapon range, for types that do not say."
see_also: [OpenTopped]
when_omitted:
  kind: value
  value: "no"
---

This Phobos key is the value [`OpenTopped.IgnoreRangefinding`](/keys/opentopped.ignorerangefinding/#scope-aircrafttype) takes on a transport type that does not set it.

```ini title="rulesmd.ini"
[General]
OpenTopped.IgnoreRangefinding=yes
```
