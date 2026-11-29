---
key: Shield.RemoveAll
scope: warheadtype
summary: "With yes, the warhead takes any shield from the objects it hits, whatever its type."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "no"
---

With `Shield.ReplaceOnly=yes` the first of [`Shield.AttachTypes`](/keys/shield.attachtypes/) replaces each shield that was not named in `Shield.RemoveTypes`. See [Attaching and removing](/systems/shields/#attaching-and-removing).
