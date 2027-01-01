---
key: RevealHouses
scope: global-rules
summary: "The default of `RevealHouses` for the types that do not set it."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "the owner, and its allies with `AllyReveal`"
---

`RevealHouses` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[AudioVisual]
RevealHouses=all
```
