---
key: Shield.ReplaceOnly
scope: warheadtype
summary: "With yes, the warhead attaches shields only where it removed one."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "no"
---

The attach type used for a removed shield is the one at the same place in `Shield.AttachTypes` as that shield in `Shield.RemoveTypes`, or the last attach type when the list is shorter. See [Attaching and removing](/systems/shields/#attaching-and-removing).
