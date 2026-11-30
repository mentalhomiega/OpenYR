---
key: DisplayIncome.Delay
scope: buildingtype
label: Per structure type
summary: "The frames over which this structure's income is added up into one text."
see_also: [DisplayIncome.AllowAI]
when_omitted:
  kind: value
  value: "the [AudioVisual] value"
---

`DisplayIncome.Delay` is a Phobos key. See the [global default](/keys/displayincome.delay/#scope-global-rules) for what the text shows. `DisplayIncome.Offset` on the structure type moves the text by that many pixels, as X,Y.

```ini title="rulesmd.ini"
[GAREFN]
DisplayIncome=yes
DisplayIncome.Delay=5
DisplayIncome.Offset=0,-20
```
