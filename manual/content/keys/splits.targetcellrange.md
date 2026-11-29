---
key: Splits.TargetCellRange
summary: "How many cells from the search point a split's random cell targets can be; below 0, no cells."
see_also: ["system:projectile-flight", "Splits.TargetingDistance"]
when_omitted:
  kind: value
  value: "3"
---

When fewer than [`Cluster`](/keys/cluster/) objects are candidates, the list is filled with random cells up to this many cells away in each direction. With a value below 0 no cells are added, and a bomblet that has nothing left to draw is not fired. See [Phobos cluster keys](/systems/projectile-flight/#phobos-cluster-keys).
