---
key: DrainMoneyDisplay.OnTarget
scope: global-rules
label: Default for drained structures
summary: "Whether a drain shows its credit text over the drained structure as well, for drainer types that do not set DrainMoneyDisplay.OnTarget."
see_also: [DrainMoneyDisplay.OnTarget.UseDisplayIncome]
when_omitted:
  kind: value
  value: "no"
---

`DrainMoneyDisplay.OnTarget` is a Phobos key. With `yes`, each payment taken from a drained refinery also shows as `-$` text over that refinery. A drainer type that sets its own `DrainMoneyDisplay.OnTarget` overrides this value.

```ini title="rulesmd.ini"
[AudioVisual]
DrainMoneyDisplay.OnTarget=yes
```
