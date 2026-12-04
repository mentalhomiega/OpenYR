---
key: AttackMove.StopWhenTargetAcquired
scope: global-rules
summary: "Whether objects stop as soon as their target is in range, for types that do not say."
when_omitted:
  kind: value
  value: "no"
---

This Phobos key is the value [`AttackMove.StopWhenTargetAcquired`](/keys/attackmove.stopwhentargetacquired/#scope-aircrafttype) takes on a type that does not set it. It is also read as [`ApproachTarget.StopWhenInRange`](/keys/approachtarget.stopwheninrange/#scope-global-rules), and the newer name wins when both are set.

```ini title="rulesmd.ini"
[General]
AttackMove.StopWhenTargetAcquired=yes
```
