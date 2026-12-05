---
key: Carryall.SizeLimit
summary: "The largest Size of vehicle this carryall lifts."
see_also: [Carryall, Carryall.Allowed, Size]
when_omitted:
  kind: value
  value: "-1, so a vehicle of any size"
---

`Carryall.SizeLimit` is an Ares key for an aircraft with [`Carryall=yes`](/keys/carryall/). The carryall lifts a vehicle only when the vehicle's [`Size`](/keys/size/) is at most this number. A number below 0 sets no limit. The vehicle must also be one any carryall may lift, as [`Carryall.Allowed`](/keys/carryall.allowed/) and [`Totable`](/keys/totable/) decide.

```ini title="rulesmd.ini"
[MYCARRYALL] ; an AircraftType
Carryall=yes
Carryall.SizeLimit=3
```
