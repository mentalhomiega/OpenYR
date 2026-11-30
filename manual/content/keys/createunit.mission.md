---
key: CreateUnit.Mission
summary: "The mission the created unit starts with."
when_omitted:
  kind: value
  value: "Guard"
---

`CreateUnit.Mission` is a Phobos key. A name that is no mission leaves the default. A computer house's unit takes [`CreateUnit.AIMission`](/keys/createunit.aimission/) when that is set.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.Mission=Hunt
```
