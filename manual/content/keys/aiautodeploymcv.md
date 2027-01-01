---
key: AIAutoDeployMCV
summary: "Whether a computer player with a construction yard unfolds further construction vehicles on its own."
see_also: [AIForbidConYard]
when_omitted:
  kind: value
  value: "yes"
---

`AIAutoDeployMCV` is a Phobos key. The key applies to vehicles that wait without an order. A team script can still unfold one.

```ini title="rulesmd.ini"
[AI]
AIAutoDeployMCV=no
```
