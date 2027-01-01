---
key: AINodeWallsOnly
summary: "Whether the walls of computer players grow only where their base plan has wall."
see_also: [AICleanWallNode]
when_omitted:
  kind: value
  value: "no"
---

`AINodeWallsOnly` is a Phobos key. Without the key, a placed wall also fills the gap to another wall piece nearby.

```ini title="rulesmd.ini"
[AI]
AINodeWallsOnly=yes
```
