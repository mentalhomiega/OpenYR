---
key: Shield.ReceivedDamage.MinMultiplier
scope: warheadtype
summary: "Scales the least damage this warhead does to a shield."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "1.0"
---

The minimum a shield takes from this warhead's hit, its type's [`ReceivedDamage.Minimum`](/keys/receiveddamage.minimum/) or the warhead's [`Shield.ReceivedDamage.Minimum`](/keys/shield.receiveddamage.minimum/), is multiplied by this value, with the fraction dropped and the result held within the range of whole numbers. See [Taking hits](/systems/shields/#taking-hits).
