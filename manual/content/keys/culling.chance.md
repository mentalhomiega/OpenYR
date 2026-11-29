---
key: Culling.Chance
summary: "The percent chance that a Culling warhead culls a weak victim, for every firer veterancy."
see_also: [Culling, "Culling.RookieChance", "Culling.VeteranChance", "Culling.EliteChance"]
when_omitted:
  kind: value
  value: "100"
---

`Culling.Chance` sets [`Culling.RookieChance`](/keys/culling.rookiechance/), [`Culling.VeteranChance`](/keys/culling.veteranchance/) and [`Culling.EliteChance`](/keys/culling.elitechance/) at once; each of those, when set, replaces it for its rank. The chance is rolled on every hit, so with `70` a victim survives two hits in a row only 9 times in 100. [Thresholds and chances](/keys/culling/#thresholds-and-chances) gives the details. An Ares key.

```ini title="rulesmd.ini"
[MYWH] ; a WarheadType
Culling=yes
Culling.RookieBelowHealth=30
Culling.Chance=70
```
