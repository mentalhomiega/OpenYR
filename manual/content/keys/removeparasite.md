---
key: RemoveParasite
summary: "Whether a hit removes the parasite from the target."
see_also: [RemoveParasite.Allow, RemoveParasite.Disallow, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "yes for damage below 0"
---

`RemoveParasite` is a Phobos key. The parasite dies, unless it is a naval one, which lets go.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
RemoveParasite=yes
```
