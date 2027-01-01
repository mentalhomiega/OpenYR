---
key: GuardRetryDelay
summary: "The frames between two looks of this armed structure for a target."
see_also: [BuildingGuardRetryDelay]
when_omitted:
  kind: value
  value: "the value of `BuildingGuardRetryDelay` in `[General]`"
---

`GuardRetryDelay` is a Phobos key. Two numbers give the lowest and the highest delay, drawn at random.

```ini title="rulesmd.ini"
[GAPILL]
GuardRetryDelay=5
```
