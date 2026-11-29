---
key: Splits.TargetingDistance
summary: "How far, in cells, an object can be from the point a split searches around and still be a bomblet's target."
see_also: ["system:projectile-flight", "Splits.TargetCellRange"]
when_omitted:
  kind: value
  value: "5"
---

Objects at this distance or farther are left out of the candidate list that [`RetargetAccuracy`](/keys/retargetaccuracy/) describes. The distance includes height unless [`Splits.TargetingDistance.Cylindrical=yes`](/keys/splits.targetingdistance.cylindrical/#scope-bullettype). See [Phobos cluster keys](/systems/projectile-flight/#phobos-cluster-keys).
