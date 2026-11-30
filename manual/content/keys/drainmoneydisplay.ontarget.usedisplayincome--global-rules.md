---
key: DrainMoneyDisplay.OnTarget.UseDisplayIncome
scope: global-rules
label: Default for the drained structure text
summary: "Whether the text over a drained structure follows that structure type's DisplayIncome.Houses and DisplayIncome.Offset, for drainer types that do not set it."
see_also: [DrainMoneyDisplay.OnTarget]
when_omitted:
  kind: value
  value: "yes"
---

`DrainMoneyDisplay.OnTarget.UseDisplayIncome` is a Phobos key. With `yes`, the text that [`DrainMoneyDisplay.OnTarget`](/keys/drainmoneydisplay.ontarget/) shows over a drained structure uses that structure type's `DisplayIncome.Houses` and `DisplayIncome.Offset`. With `no`, it uses the drainer type's `DrainMoneyDisplay.Houses` and `DrainMoneyDisplay.Offset`.
