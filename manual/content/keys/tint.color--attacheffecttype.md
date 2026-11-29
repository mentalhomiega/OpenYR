---
key: Tint.Color
scope: attacheffecttype
label: Effect tint colour
summary: "The red, green and blue amounts added to the object’s colours while the effect is active."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "no tint"
---

Three numbers from 0 to 255. The palette keeps five bits of red and blue and six of green, so each is rounded down to that precision. The tints of every active shield and effect on an object combine bit by bit, as palette colours do. [`Tint.VisibleToHouses`](/keys/tint.visibletohouses/#scope-attacheffecttype) limits who sees it. See [Tint](/systems/attached-effect-types/#tint).
