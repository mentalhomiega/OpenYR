---
key: Shield.RemoveTypes
scope: warheadtype
summary: "Shield types the warhead takes from the objects it hits."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "none"
---

An object whose shield is one of these loses it, and the shield's animation goes with it. The object's own `ShieldType` is not given back. See [Attaching and removing](/systems/shields/#attaching-and-removing).
