---
key: Conventional.IgnoreUnits
scope: warheadtype
summary: "Whether a `Conventional=yes` warhead splashes when it hits a ship."
see_also: [Conventional, SplashList, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[General]`"
---

`Conventional.IgnoreUnits` is a Phobos key. With `yes` a hit on a ship splashes as one on open water does. Otherwise it plays `AnimList`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
Conventional.IgnoreUnits=yes
```
