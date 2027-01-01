---
key: AffectsNeutral
summary: "Whether the warhead acts on objects of neutral houses."
see_also: [AffectsEnemies, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "yes"
---

`AffectsNeutral` is a Phobos key. A neutral house has `MultiplayPassive=yes`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
AffectsNeutral=no
```
