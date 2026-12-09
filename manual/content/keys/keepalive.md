---
key: KeepAlive
summary: Whether owning an object of this type keeps a player in the game.
see_also: [BaseUnit, Insignificant, DontScore]
when_omitted:
  kind: context-dependent
  note: A structure type that is neither Insignificant=yes nor DontScore=yes counts as yes; every other type counts as no.
---

With `KeepAlive=yes`, a player who owns a living object of this type is not defeated in a [short game](/formats/spawn-ini/). With `KeepAlive=no`, the object never keeps its owner in the game, even if it is a structure.

The key changes the short game only once some object type sets it, to either value. From then on a player is defeated when they own no object that keeps them alive and no vehicle of a [`BaseUnit`](/keys/baseunit/) type. A structure keeps its owner alive unless its type sets [`Insignificant=yes`](/keys/insignificant/), `DontScore=yes` or `KeepAlive=no`. This includes a structure that can undeploy into a vehicle, which the `BaseUnit` page says the usual test does not count.

If no type sets `KeepAlive`, the short game keeps its usual test: a player loses when they own no structure and no `BaseUnit` vehicle. In the long game, where a player loses with no objects left at all, a living object with `KeepAlive=yes` also keeps its owner in the game, even if its type is `Insignificant=yes` and it is the only object left. `KeepAlive=no` changes nothing there. Mental Omega's co-operative maps hand every seat such a flag building, so that a seat whose own objects arrive a few frames late is not defeated.

Scenario trigger events 87 (All KeepAlives destroyed) and 88 (All KeepAlive buildings destroyed) use the same test for the house named in the event. Event 87 holds while that house owns no object that keeps it alive and no `BaseUnit` vehicle. Event 88 holds while it owns no structure that keeps it alive; a vehicle or soldier with `KeepAlive=yes` does not count for it. Both hold on every check while the condition is true, so a trigger that waits on one springs on the first check after the house loses its last such object.

```ini title="rulesmd.ini"
[MCV]    ; example VehicleType
KeepAlive=yes
[GAWALL] ; example BuildingType
KeepAlive=no
```

With this example, a player who owns only an MCV and `GAWALL` walls is still in the game, and a player with only walls is defeated.
