---
key: Shield.AttachTypes
scope: warheadtype
summary: "Shield types the warhead gives to the objects it hits."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "none"
---

A list of shield types. Only the first is used: an object without a shield receives it at its starting strength. An object with a shield keeps it, unless [`Shield.ReplaceNonRespawning`](/keys/shield.replacenonrespawning/) lets the type replace a shield that is down for good, or [`Shield.ReplaceOnly`](/keys/shield.replaceonly/) pairs it with a removed shield. Objects are reached as a critical hit reaches them, and the warhead's `Verses` must not be 0% against the object's armor unless `EffectsRequireVerses=no`. A type with no `Strength` attaches nothing. See [Attaching and removing](/systems/shields/#attaching-and-removing).
