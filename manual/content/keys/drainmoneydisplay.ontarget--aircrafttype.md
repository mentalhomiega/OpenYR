---
key: DrainMoneyDisplay.OnTarget
scope: aircrafttype
label: Per drainer type
summary: "Whether this type's drain also shows its credit text over the drained structure."
see_also: [DrainMoneyDisplay.OnTarget.UseDisplayIncome]
when_omitted:
  kind: value
  value: "the [AudioVisual] value"
---

`DrainMoneyDisplay.OnTarget` is a Phobos key for the type that does the draining. `DrainMoneyDisplay=yes` shows each payment as `+$` text over the drainer, and `DrainMoneyDisplay.Houses` and `DrainMoneyDisplay.Offset` choose who sees it and where. See the [global default](/keys/drainmoneydisplay.ontarget/#scope-global-rules) for the text over the drained structure.
