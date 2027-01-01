---
key: FireUp
scope: technotype
summary: The frame of the firing sequence on which a vehicle with a shape fires.
see_also: ["FireUp.ResetInRetarget"]
when_omitted:
  kind: computed
  note: The vehicle fires as its firing sequence starts.
---

`FireUp` of a vehicle is a Phobos key. It applies to a vehicle that has a shape and no turret, such as the Dolphin. Frames count from `0`.

```ini title="artmd.ini"
[MYUNIT]
FireUp=3
```
