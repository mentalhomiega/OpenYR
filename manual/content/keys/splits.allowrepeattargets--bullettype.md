---
key: Splits.AllowRepeatTargets
scope: bullettype
summary: "With yes, a split's bomblets cycle through the candidates, so an object can be the target of several."
see_also: ["system:projectile-flight"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Splits.AllowRepeatTargets, which is no by default."
---

With `yes`, a bomblet that draws a new target takes the next candidate in the list, starting from a random one and going round again after the last, instead of a random candidate that is then removed. Random cells are added only when no object is a candidate. A bomblet that draws the firer and loses the [`RetargetSelf.Probability`](/keys/retargetself.probability/) roll takes the candidate after it. See [Phobos cluster keys](/systems/projectile-flight/#phobos-cluster-keys).
