---
key: AttackMove.PursuitTarget
scope: aircrafttype
summary: "Makes an object of this type approach its target itself, not a spot at weapon range."
when_omitted:
  kind: value
  value: "no"
---

`AttackMove.PursuitTarget` is a Phobos key for a vehicle, infantry or aircraft type. With `yes`, an object on its way to attack a target heads for the target itself, not for a spot at weapon range from it, and keeps closing on it while it moves. If [`ApproachTarget.StopWhenInRange`](/keys/approachtarget.stopwheninrange/#scope-aircrafttype) is on for the type, the object stops once the target is in range. It is the older name of [`ApproachTarget.PursuitTarget`](/keys/approachtarget.pursuittarget/#scope-aircrafttype), which wins when both are set.

```ini title="rulesmd.ini"
[LTNK] ; example type
AttackMove.PursuitTarget=yes
```
