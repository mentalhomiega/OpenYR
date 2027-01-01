---
key: AIForbidConYard
summary: "Whether computer players cannot place construction yards."
see_also: [AIAutoDeployMCV]
when_omitted:
  kind: value
  value: "no"
---

`AIForbidConYard` is a Phobos key. The key also stops them from rebuilding a yard that was destroyed. Vehicles can still unfold into one.

```ini title="rulesmd.ini"
[AI]
AIForbidConYard=yes
```
