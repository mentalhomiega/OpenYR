---
key: NoManualMove
scope: aircrafttype
summary: "With yes, the player cannot order this object to move, nor a structure of this type to undeploy."
see_also: [UndeploysInto]
when_omitted:
  kind: value
  value: "no"
---

`NoManualMove` is a Phobos key. With `yes`, the player gets no move cursor for the object and cannot send it anywhere, which also rules out orders that need it to move, such as entering a transport. It can still be ordered to attack. A structure of this type with [`UndeploysInto`](/keys/undeploysinto/) set gets no move cursor either, so a click on the map does not make it undeploy.

Orders that do not come from the player still move the object: scripts, triggers and the computer's own control work as usual.

```ini title="rulesmd.ini"
[MyTurretVehicle] ; example VehicleType
NoManualMove=yes
```
