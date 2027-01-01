---
key: AffectsVeterancy
summary: "The ranks of the objects the warhead acts on."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "`all`"
---

`AffectsVeterancy` is a Phobos key. The list takes `rookie`, `veteran`, `elite`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
AffectsVeterancy=veteran,elite
```
