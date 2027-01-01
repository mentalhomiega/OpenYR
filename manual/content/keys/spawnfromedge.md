---
key: SpawnFromEdge
summary: "The map edge a plane for a paradrop or an airstrike comes from: `owner` for the edge of its owner, `closest` for the one closest to the target, or `random`."
see_also: ["system:aircraft-keys"]
when_omitted:
  kind: value
  value: "default"
---

`SpawnFromEdge` is a Phobos key. `[General]` has `AircraftSpawnFromEdge`.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
SpawnFromEdge=closest
```
