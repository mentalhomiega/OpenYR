---
key: SelfHealing.EnabledBy
scope: shieldtype
summary: "Structure types one of which the owner must have working for the shield to heal or come back."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "none"
---

With a list, the shield heals and comes back only while its owner has a working structure of a listed type: built, powered and not being sold. Without one, its self-healing and respawn waits pause and keep the time they have left. An empty list needs no structure. See [Recovering](/systems/shields/#recovering).
