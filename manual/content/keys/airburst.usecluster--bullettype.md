---
key: Airburst.UseCluster
scope: bullettype
summary: "With yes, an Airburst projectile fires its AirburstWeapon at only Cluster of the cells it covers."
see_also: ["system:projectile-flight", "Cluster"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Airburst.UseCluster, which is no by default."
---

The cells are counted from the centre cell outwards. They are picked evenly, from the centre to the edge, or at random with [`Airburst.RandomClusters=yes`](/keys/airburst.randomclusters/). A `Cluster` above the number of cells fires more than once at some of them. See [Phobos cluster keys](/systems/projectile-flight/#phobos-cluster-keys).
