---
key: ApproachTarget.PursuitTarget
scope: aircrafttype
summary: "Makes an object of this type approach its target itself, not a spot at weapon range."
when_omitted:
  kind: value
  value: "no"
---

`ApproachTarget.PursuitTarget` is a Phobos key for a vehicle, infantry or aircraft type. With `yes`, an object on its way to attack a target heads for the target itself, not for a spot at weapon range from it, and keeps closing on it while it moves. If [`ApproachTarget.StopWhenInRange`](/keys/approachtarget.stopwheninrange/#scope-aircrafttype) is on for the type, the object stops once the target is in range. [`AttackMove.PursuitTarget`](/keys/attackmove.pursuittarget/#scope-aircrafttype) is read as the same key; when both are set, `ApproachTarget.PursuitTarget` wins.

```ini title="rulesmd.ini"
[LTNK] ; example type
ApproachTarget.PursuitTarget=yes
```
