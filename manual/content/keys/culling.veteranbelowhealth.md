---
key: Culling.VeteranBelowHealth
summary: "The health below which a veteran firer's Culling warhead culls its victim."
see_also: [Culling, "Culling.Chance"]
when_omitted:
  kind: value
  value: "0"
---

`Culling.VeteranBelowHealth` is a whole number read when the warhead sets [`Culling=yes`](/keys/culling/): a percentage of full strength from `1` to `100`, `0` for the red health band, `-1` for the red or yellow band, or `-2` for any health. It applies when the firer is a veteran. [Thresholds and chances](/keys/culling/#thresholds-and-chances) gives the details. An Ares key.
