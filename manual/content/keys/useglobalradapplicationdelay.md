---
key: UseGlobalRadApplicationDelay
summary: "Whether every kind of radiation hurts objects at the pace set in `[Radiation]`."
see_also: [RadApplicationDelay, RadApplicationDelay.Building]
when_omitted:
  kind: value
  value: "yes"
---

`UseGlobalRadApplicationDelay` is a Phobos key. With `no`, the `RadApplicationDelay` and `RadApplicationDelay.Building` of a kind of radiation apply to it.

```ini title="rulesmd.ini"
[Radiation]
UseGlobalRadApplicationDelay=no
```
