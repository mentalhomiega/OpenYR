---
key: CreateUnit.Facing
summary: "The facing of the created unit, 0 to 255."
when_omitted:
  kind: value
  value: "0"
---

`CreateUnit.Facing` is a Phobos key. Only the low eight bits count, and [`CreateUnit.RandomFacing`](/keys/createunit.randomfacing/), which is on by default, takes precedence over it.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.Facing=64
```
