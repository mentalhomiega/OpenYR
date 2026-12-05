---
key: DecloakDamagedTargets
scope: warheadtype
summary: "With no, a cloaked object hit by this warhead stays cloaked."
see_also: [Cloakable, Sonar.Duration, "system:cloaking"]
when_omitted:
  kind: value
  value: "the [General] value"
---

`DecloakDamagedTargets` is a Phobos key. A cloaked object that survives a hit normally starts to uncloak. With `no`, a hit from this warhead leaves the cloak alone. The key does not stop a [`Sonar.Duration`](/keys/sonar.duration/) warhead from decloaking what it hits.

When the warhead leaves the key out, the [`[General]` value](/keys/decloakdamagedtargets/#scope-global-rules) applies.

```ini title="rulesmd.ini"
[MyQuietWH] ; example Warhead
DecloakDamagedTargets=no
```
