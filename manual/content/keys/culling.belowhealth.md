---
key: Culling.BelowHealth
summary: "The health below which a Culling warhead culls its victim, for every firer veterancy."
see_also: [Culling, "Culling.Chance", "Culling.RookieBelowHealth"]
when_omitted:
  kind: value
  value: "0 for a rookie or veteran firer, -1 for an elite one"
---

`Culling.BelowHealth` sets [`Culling.RookieBelowHealth`](/keys/culling.rookiebelowhealth/), [`Culling.VeteranBelowHealth`](/keys/culling.veteranbelowhealth/) and [`Culling.EliteBelowHealth`](/keys/culling.elitebelowhealth/) at once; each of those, when set, replaces it for its rank. It is read when the warhead sets [`Culling=yes`](/keys/culling/). [Thresholds and chances](/keys/culling/#thresholds-and-chances) gives the values it takes. An Ares key.

```ini title="rulesmd.ini"
[MYWH] ; a WarheadType
Culling=yes
Culling.BelowHealth=50
Culling.Chance=100
```
