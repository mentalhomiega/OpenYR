---
key: Shield.ReceivedDamage.Maximum
scope: warheadtype
summary: "The most damage this warhead does to a shield, in place of the shield type's."
see_also: ["system:shields", "Shield.ReceivedDamage.MaxMultiplier"]
when_omitted:
  kind: inherited
  note: "The hit shield type's ReceivedDamage.Maximum."
---

Replaces the shield type's [`ReceivedDamage.Maximum`](/keys/receiveddamage.maximum/) for this warhead's hits, on any shield type, before [`Shield.ReceivedDamage.MaxMultiplier`](/keys/shield.receiveddamage.maxmultiplier/) scales it. See [Taking hits](/systems/shields/#taking-hits).
