---
key: Refinery.UseNormalActiveAnim
summary: "Whether this refinery plays its `ActiveAnim` keys like any other structure."
see_also: [ActiveAnim]
when_omitted:
  kind: value
  value: "no"
---

`Refinery.UseNormalActiveAnim` is a Phobos key. Without the key, a refinery picks one of its four active animations by how full its house's storage is.

```ini title="artmd.ini"
[GAWEAP]
Refinery.UseNormalActiveAnim=yes
```
