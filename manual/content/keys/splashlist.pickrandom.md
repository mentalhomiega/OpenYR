---
key: SplashList.PickRandom
summary: "Whether the animation is picked from `SplashList` at random."
see_also: [SplashList, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`SplashList.PickRandom` is a Phobos key. Without this and `SplashList.CreateAll` the damage decides.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
SplashList.PickRandom=yes
```
