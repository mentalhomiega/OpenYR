---
key: AllowTransfer
scope: shieldtype
label: Shield moves with its object
summary: "Whether the shield stays with its object when the object deploys, undeploys or changes type."
see_also: ["system:shields", "AllowTransfer.Convert"]
when_omitted:
  kind: value
  value: "yes for a shield a warhead attached, no for the object type’s own"
---

With `yes` the shield, with its strength share and timers, goes to the object that replaces this one. With `no` the new object takes the shield of its own type's `ShieldType` instead, keeping the old shield's share of strength and timers, or none when that type names no shield. See [Changing type](/systems/shields/#changing-type).
