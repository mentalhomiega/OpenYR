---
key: Deploy.SkipPassengerUnload
summary: "A deploy order never unloads the passengers."
see_also: ["system:deploying"]
when_omitted:
  kind: value
  value: "no"
---

`Deploy.SkipPassengerUnload` is a Phobos key.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
Deploy.SkipPassengerUnload=yes
```
