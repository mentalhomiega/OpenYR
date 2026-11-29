---
key: AutoDeath.AllowLimboed
scope: global-rules
summary: "Whether AutoDeath conditions are checked for passengers, for types that do not say."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "yes"
---

This Phobos key is the value [`AutoDeath.AllowLimboed`](/keys/autodeath.allowlimboed/#scope-aircrafttype) takes on a type that does not set it.

```ini title="rulesmd.ini"
[CombatDamage]
AutoDeath.AllowLimboed=no ; passengers wait until they leave
```
