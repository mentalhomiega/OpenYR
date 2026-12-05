---
key: Tint.Intensity
scope: attacheffecttype
label: Effect tint brightness
summary: "The amount added to the object’s brightness while the effect is active."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "0"
---

1.0 is the normal object lighting, so `0.3` draws the object a third brighter and a negative value darker. The result stays between none and twice the normal lighting. Intensities of every active shield and effect add. See [Tint](/systems/attached-effect-types/#tint).
