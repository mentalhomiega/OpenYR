---
key: UnlimboDetonate.KeepSelected
summary: "Whether the firer is selected again if it was before."
see_also: [UnlimboDetonate, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "yes"
---

`UnlimboDetonate.KeepSelected` is a Phobos key. Another selection made in the meantime stays.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
UnlimboDetonate.KeepSelected=no
```
