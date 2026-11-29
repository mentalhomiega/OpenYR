---
key: Splits.TargetingDistance.Cylindrical
scope: bullettype
summary: "With yes, a split's candidate search ignores how high an object is."
see_also: ["system:projectile-flight"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Splits.TargetingDistance.Cylindrical, which is no by default."
---

With `yes`, [`Splits.TargetingDistance`](/keys/splits.targetingdistance/) is measured across the ground only, so an aircraft above the search point is as near as an object at its height. See [Phobos cluster keys](/systems/projectile-flight/#phobos-cluster-keys).
