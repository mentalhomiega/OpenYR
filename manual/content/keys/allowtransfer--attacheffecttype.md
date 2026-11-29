---
key: AllowTransfer
scope: attacheffecttype
label: Effect moves with its object
summary: "Whether the effect stays with its object when the object deploys, undeploys or changes type."
see_also: ["system:attached-effect-types", "AllowTransfer.Convert"]
when_omitted:
  kind: value
  value: "no for an effect the object type attached, yes for any other"
---

An effect that does not move ends with the old object. When an object changes type where it stands, an effect that may not move also ends unless the new type's `AttachEffect.AttachTypes` lists it, and so does an effect the new type does not suit by its `AffectTypes`, `IgnoreTypes` or `AffectsTarget`. See [Changing type](/systems/attached-effect-types/#changing-type).
