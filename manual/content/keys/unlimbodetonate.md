---
key: UnlimboDetonate
summary: "Whether a firer that left the map with its shot comes back where the shot bursts."
see_also: [UnlimboDetonate.ForceLocation, LimboLaunch, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`UnlimboDetonate` is a Phobos key. The weapon needs `LimboLaunch=yes`, and the warhead must not be a parasite. The firer does not fire while it moves.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
UnlimboDetonate=yes
```
