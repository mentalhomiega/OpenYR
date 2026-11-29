---
key: SpyEffect.KeepRadar
summary: "With yes, the reveal from SpyEffect.RevealRadar outlasts the loss of the spied structure."
see_also: ["SpyEffect.RevealRadar", "SpyEffect.Custom", Radar]
when_omitted:
  kind: value
  value: "no"
---

`SpyEffect.KeepRadar` is an Ares key. It applies only to a structure with [`SpyEffect.RevealRadar=yes`](/keys/spyeffect.revealradar/). With `SpyEffect.KeepRadar=yes`, the owner's vehicles, infantry and aircraft go on revealing the map to the spy's side after the structure is destroyed, sold or captured. The reveal then lasts for the rest of the game, and a structure the owner builds or takes later does not end it.

```ini title="rulesmd.ini"
[MYRADAR] ; example BuildingType
Radar=yes
SpyEffect.Custom=yes
SpyEffect.RevealRadar=yes
SpyEffect.KeepRadar=yes
```
