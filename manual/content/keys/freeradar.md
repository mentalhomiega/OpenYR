---
key: FreeRadar
summary: Whether the scenario grants the radar map without a radar structure.
see_also: ["system:power"]
when_omitted:
  kind: value
  value: "no"
---

```ini title="map file"
[Basic]
FreeRadar=yes
```

The player has the radar map without owning a working [`Radar=yes`](/keys/radar/) structure. A shortage of power does not switch it off. The radar map still goes off during an ion storm and during a radar blackout.
