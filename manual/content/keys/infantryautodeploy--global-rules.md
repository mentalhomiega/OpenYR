---
key: InfantryAutoDeploy
scope: global-rules
summary: "The default of `InfantryAutoDeploy` for the types that do not set it."
see_also: ["system:deploying"]
when_omitted:
  kind: value
  value: "no"
---

`InfantryAutoDeploy` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[General]
InfantryAutoDeploy=yes
```
