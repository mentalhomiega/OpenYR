---
key: WarpAway
scope: global-rules
summary: "The animation played where a temporal weapon erases its target."
see_also: [Temporal, ChronoSparkle1, "system:temporal-weapons"]
when_omitted:
  kind: value
  value: none
---

Plays where the target stood when a [temporal](/systems/temporal-weapons/#erasing-it) weapon's warp runs out and the target is removed.

```ini title="rulesmd.ini"
[General]
WarpAway=MYWARPAWAY ; an AnimType registered in [Animations]
```
