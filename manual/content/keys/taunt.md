---
key: Taunt
summary: "Whether the targets attack the firer."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`Taunt` is a Phobos key. Objects that the player commands are taunted too. Those that cannot fire at the firer are not.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
Taunt=yes
```
