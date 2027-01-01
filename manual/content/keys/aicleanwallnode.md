---
key: AICleanWallNode
summary: "Whether computer players give up planned walls that protect nothing."
see_also: [AINodeWallsOnly]
when_omitted:
  kind: value
  value: "no"
---

`AICleanWallNode` is a Phobos key. A planned wall is given up when no structure with `ProtectWithWall=yes` stands beside it.

```ini title="rulesmd.ini"
[AI]
AICleanWallNode=yes
```
