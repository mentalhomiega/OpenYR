---
key: AirburstWeapon.SourceScatterMin
summary: "The smallest distance, in cells, a bomblet's start is moved in a random direction."
see_also: ["system:projectile-flight"]
when_omitted:
  kind: value
  value: "0"
---

When `AirburstWeapon.SourceScatterMin` or `AirburstWeapon.SourceScatterMax` is above 0, each bomblet of an `Airburst=yes` or `Splits=yes` projectile starts a random distance between the two from where it would start, in a random direction. A start that would leave the map stays where it was. See [Phobos cluster keys](/systems/projectile-flight/#phobos-cluster-keys).
