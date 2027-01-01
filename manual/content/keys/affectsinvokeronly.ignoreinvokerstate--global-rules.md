---
key: AffectsInvokerOnly.IgnoreInvokerState
scope: global-rules
summary: "Whether a warhead with `AffectsInvokerOnly` does nothing when no object fired it."
see_also: [AffectsInvokerOnly, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "yes"
---

`AffectsInvokerOnly.IgnoreInvokerState` is a Phobos key. With `no` it then acts on every object.

```ini title="rulesmd.ini"
[CombatDamage]
AffectsInvokerOnly.IgnoreInvokerState=no
```
