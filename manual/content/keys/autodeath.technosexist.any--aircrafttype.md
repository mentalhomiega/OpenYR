---
key: AutoDeath.TechnosExist.Any
scope: aircrafttype
summary: "With no, every type of AutoDeath.TechnosExist must exist."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "yes"
---

With `yes`, one existing type that [`AutoDeath.TechnosExist`](/keys/autodeath.technosexist/) lists is enough to kill the object. With `no`, every listed type must exist.
