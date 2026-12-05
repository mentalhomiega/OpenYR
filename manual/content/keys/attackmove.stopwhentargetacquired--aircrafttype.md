---
key: AttackMove.StopWhenTargetAcquired
scope: aircrafttype
summary: "Makes an object of this type stop as soon as its target is in range."
when_omitted:
  kind: value
  value: "the [General] value"
---

`AttackMove.StopWhenTargetAcquired` is a Phobos key for a vehicle, infantry or aircraft type. With `yes`, an object on its way to attack a target, whether on an attack order, an area guard or an attack-move, drops its destination and stands still as soon as the target is within weapon range, where without it the object finishes the leg to the spot it picked at the edge of its range. Set to `no` it keeps that behaviour for this type whatever the [General] value is. It is the older name of [`ApproachTarget.StopWhenInRange`](/keys/approachtarget.stopwheninrange/#scope-aircrafttype), which wins when both are set.

```ini title="rulesmd.ini"
[HTNK] ; example type
AttackMove.StopWhenTargetAcquired=yes
```
