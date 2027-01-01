---
key: Conventional.IgnoreUnits
scope: global-rules
summary: "Whether a `Conventional=yes` warhead splashes when it hits a ship."
see_also: [Conventional, SplashList, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "yes"
---

`Conventional.IgnoreUnits` is a Phobos key. With `no` a hit on a ship plays `AnimList`.

```ini title="rulesmd.ini"
[General]
Conventional.IgnoreUnits=no
```
