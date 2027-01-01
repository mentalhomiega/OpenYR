---
key: FireUp.ResetInRetarget
summary: "Whether a vehicle with `FireUp` starts its firing sequence again when it gets another target."
see_also: ["system:object-drawing"]
when_omitted:
  kind: value
  value: "yes"
---

`FireUp.ResetInRetarget` is a Phobos key. With `no` it does so only when that target is out of range.

```ini title="artmd.ini"
[MYUNIT]
FireUp.ResetInRetarget=no
```
