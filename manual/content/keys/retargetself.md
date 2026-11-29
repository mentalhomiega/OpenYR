---
key: RetargetSelf
summary: "Whether a bomblet from a splitting projectile can pick the carrier's firer as its target."
see_also: [RetargetAccuracy, RetargetSelf.Probability, Splits]
when_omitted:
  kind: value
  value: "yes"
---

With `no`, the firer is left out of the candidate list that [`RetargetAccuracy`](/keys/retargetaccuracy/) describes, so a bomblet that draws a new target never aims at it. Its splash can still reach the firer. Ares and Phobos both read this key on a [`Splits=yes`](/keys/splits/) projectile.
