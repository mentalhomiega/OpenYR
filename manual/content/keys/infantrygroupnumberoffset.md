---
key: InfantryGroupNumberOffset
summary: Where a selected infantry unit whose type has no pips prints its control group number.
see_also: [InfantryWithPipGroupNumberOffset, MaxPips]
when_omitted:
  kind: value
  value: "-4,-39"
---

`InfantryGroupNumberOffset=` sets where a selected infantry unit whose type has no pips prints its control group number. The value is a horizontal and a vertical offset in pixels. [Control group numbers](/formats/ui-ini/#control-group-numbers) covers the point it is measured from and which types count as having pips.

```ini title="UIMD.INI"
[Pips]
InfantryGroupNumberOffset=-4,-10
```
