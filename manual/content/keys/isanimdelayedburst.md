---
key: IsAnimDelayedBurst
summary: "Whether every shot of a burst waits for the firing animation of this structure."
see_also: [IsAnimDelayedFire]
when_omitted:
  kind: value
  value: "yes"
---

`IsAnimDelayedBurst` is a Phobos key. The key applies with `IsAnimDelayedFire=yes`. With `no`, only the first shot of a burst waits.

```ini title="artmd.ini"
[GAWEAP]
IsAnimDelayedBurst=no
```
