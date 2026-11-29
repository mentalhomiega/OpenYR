---
key: Strength
scope: shieldtype
label: Shield strength
see_also: ["system:shields", "InitialStrength"]
when_omitted:
  kind: value
  value: "0"
---

The full strength of a shield of this type, a second pool that hits on its object use up before they reach the object. A shield type with `Strength=0`, the default, gives no shield. [`InitialStrength`](/keys/initialstrength/) sets where a new shield starts. [Shields](/systems/shields/) describes how shields work.
