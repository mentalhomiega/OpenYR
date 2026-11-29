---
key: Shield.ReceivedDamage.MaxMultiplier
scope: warheadtype
summary: "Scales the most damage this warhead does to a shield."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "1.0"
---

The maximum a shield takes from this warhead's hit, its type's [`ReceivedDamage.Maximum`](/keys/receiveddamage.maximum/) or the warhead's [`Shield.ReceivedDamage.Maximum`](/keys/shield.receiveddamage.maximum/), is multiplied by this value, with the fraction dropped and the result held within the range of whole numbers. See [Taking hits](/systems/shields/#taking-hits).
