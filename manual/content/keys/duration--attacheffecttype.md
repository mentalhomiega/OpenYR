---
key: Duration
scope: attacheffecttype
summary: "Frames the attached effect lasts; a negative value lasts until the effect is removed."
see_also: ["system:attached-effect-types", "Duration.ApplyFirepowerMult", "Duration.ApplyArmorMultOnTarget"]
when_omitted:
  kind: value
  value: "0"
---

The effect counts down one frame on each of the object's frames, and not while the object is inside a transport or building or being warped out. An `AttachEffect.DurationOverrides` value replaces it. With 0 a weapon's or warhead's effect ends on the object's next frame. See [Duration](/systems/attached-effect-types/#duration).
