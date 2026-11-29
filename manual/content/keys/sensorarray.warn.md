---
key: SensorArray.Warn
summary: "With no, detecting an object of this type raises no radar event."
see_also: [SensorArray, SensorsSight, "system:cloaking"]
when_omitted:
  kind: value
  value: "yes"
---

`SensorArray.Warn` is an Ares key for any object type. With `no`, a house that senses an object of this type through a [sensor array](/keys/sensorarray/) or another [`SensorsSight`](/keys/sensorssight/) object gets no enemy-sensed radar event for it. The object still shows as a shadowy outline and can still be targeted; only the warning is dropped. With yes, the event follows [the usual rules](/systems/cloaking/#what-sensing-changes).

```ini title="rulesmd.ini"
[MYDRONE] ; a VehicleType
SensorArray.Warn=no
```
