---
key: AnimList.CreationInterval
summary: "How many bursts of a shooter go by without an animation after one with it."
see_also: [AnimList, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "0"
---

`AnimList.CreationInterval` is a Phobos key. The bursts of each shooter are counted on their own. It suits weapons that fire very often.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
AnimList.CreationInterval=2
```
