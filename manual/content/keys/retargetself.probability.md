---
key: RetargetSelf.Probability
summary: "The chance that a bomblet which draws the carrier's firer keeps it as its target."
see_also: [RetargetAccuracy, RetargetSelf]
when_omitted:
  kind: value
  value: "0.5"
---

Write it as a fraction from `0` to `1` or as a percentage. A bomblet that does not keep the firer draws once more from the candidate list, and that draw can pick the firer again. The roll uses the game's synchronised random numbers and is made only when the firer is drawn. This is a Phobos key; it does nothing with [`RetargetSelf=no`](/keys/retargetself/).
