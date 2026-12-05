---
key: Airburst.TargetAsSource
summary: "With yes, the bomblets of an Airburst projectile start at their own targets."
see_also: ["system:projectile-flight"]
when_omitted:
  kind: value
  value: "no"
---

Each bomblet starts at the centre of the cell or object it is aimed at instead of the projectile's position. This needs `Airburst=yes`, and also moves the bomblets of an `Airburst=yes`, [`Splits=yes`](/keys/splits/) projectile. [`Airburst.TargetAsSource.SkipHeight`](/keys/airburst.targetassource.skipheight/#scope-bullettype) keeps the projectile's height. See [Phobos cluster keys](/systems/projectile-flight/#phobos-cluster-keys).
