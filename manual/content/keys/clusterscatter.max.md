---
key: ClusterScatter.Max
summary: "The farthest distance, in cells, that the later blasts of a Cluster projectile land from the first."
see_also: [Cluster, ClusterScatter.Min]
when_omitted:
  kind: value
  value: "2.0"
---

`ClusterScatter.Max` is a Phobos key. A projectile with [`Cluster`](/keys/cluster/) above 1 that does not split puts each blast after the first a random distance from the point of impact, between `ClusterScatter.Min` and `ClusterScatter.Max` cells. The distance is drawn again for every blast. Fractions of a cell are allowed.

```ini title="rulesmd.ini"
[MyClusterShell] ; example Projectile
Cluster=4
ClusterScatter.Min=0.5
ClusterScatter.Max=3
```
