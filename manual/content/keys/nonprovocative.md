---
key: Nonprovocative
summary: "Whether the warhead goes unanswered."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`Nonprovocative` is a Phobos key. Targets do not fire back, teams and triggers do not count it as an attack, and its victim gets no warning.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
Nonprovocative=yes
```
