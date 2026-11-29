---
key: Shield.ReceivedDamage.Minimum
scope: warheadtype
summary: "The least damage this warhead does to a shield, in place of the shield type's."
see_also: ["system:shields", "Shield.ReceivedDamage.MinMultiplier"]
when_omitted:
  kind: inherited
  note: "The hit shield type's ReceivedDamage.Minimum."
---

Replaces the shield type's [`ReceivedDamage.Minimum`](/keys/receiveddamage.minimum/) for this warhead's hits, on any shield type, before [`Shield.ReceivedDamage.MinMultiplier`](/keys/shield.receiveddamage.minmultiplier/) scales it. See [Taking hits](/systems/shields/#taking-hits).
