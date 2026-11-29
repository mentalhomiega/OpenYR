---
key: AttachEffect.AttachOnOwnerChange
summary: "With yes, an object that a house of this country takes over gets the country's attached effects."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: inherited
  note: "[General] AttachEffects.AttachOnOwnerChange, which is no by default."
---

The effects are attached as the owner changes, after the old owner's effects with `DiscardOn=ownerchange` are marked to end, with the new owner as their house. An object that has not had its first frame yet gets the new owner's effects then instead. See [Where effects come from](/systems/attached-effect-types/#where-effects-come-from).
