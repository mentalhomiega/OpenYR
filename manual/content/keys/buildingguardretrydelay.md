---
key: BuildingGuardRetryDelay
summary: "The frames between two looks of an armed structure for a target."
see_also: [GuardRetryDelay]
when_omitted:
  kind: value
  value: "the delay of the guard mission"
---

`BuildingGuardRetryDelay` is a Phobos key. Two numbers give the lowest and the highest delay, drawn at random. A structure type can set its own value with [`GuardRetryDelay`](/keys/guardretrydelay/).

```ini title="rulesmd.ini"
[General]
BuildingGuardRetryDelay=5,15
```
