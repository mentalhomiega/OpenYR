---
key: AutoDeath.TechnosDontExist.AllowLimboed
scope: aircrafttype
summary: "Whether objects off the map, such as passengers, count for AutoDeath.TechnosDontExist."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "the [CombatDamage] value"
---

With `yes`, every object a house owns counts toward [`AutoDeath.TechnosDontExist`](/keys/autodeath.technosdontexist/), including passengers and other objects off the map. With `no`, only objects on the map count. When the type leaves the key out, the [`[CombatDamage]` value](/keys/autodeath.technosdontexist.allowlimboed/#scope-global-rules) applies.
