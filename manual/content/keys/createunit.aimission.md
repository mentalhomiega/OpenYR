---
key: CreateUnit.AIMission
summary: "The mission a computer house's created unit starts with."
when_omitted:
  kind: value
  value: "the CreateUnit.Mission value"
---

`CreateUnit.AIMission` is a Phobos key. A unit made for a house that is not human starts this mission in place of [`CreateUnit.Mission`](/keys/createunit.mission/).

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.AIMission=Hunt
```
