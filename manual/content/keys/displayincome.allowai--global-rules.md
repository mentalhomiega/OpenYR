---
key: DisplayIncome.AllowAI
scope: global-rules
label: Income text of computer players
summary: "Whether income text also shows for computer players' structures."
see_also: [DisplayIncome.Delay]
when_omitted:
  kind: value
  value: "yes"
---

`DisplayIncome.AllowAI` is a Phobos key. With `no`, a structure owned by a computer player never shows its income text, whatever its `DisplayIncome` says; this hides what cheating computer players earn.

```ini title="rulesmd.ini"
[AudioVisual]
DisplayIncome.AllowAI=no
```
