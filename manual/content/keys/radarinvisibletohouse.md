---
key: RadarInvisibleToHouse
summary: "The houses whose radar leaves out an object with `RadarInvisible=yes`."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "enemies"
---

`RadarInvisibleToHouse` is a Phobos key.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
RadarInvisibleToHouse=owner,enemies
```
