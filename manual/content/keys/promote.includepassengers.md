---
key: Promote.IncludePassengers
summary: "With yes, every Trainable passenger takes this transport's rank whenever that rank changes."
see_also: [Trainable, "InitialPayload.Types", "system:veterancy"]
when_omitted:
  kind: value
  value: "no"
---

`Promote.IncludePassengers=yes` sets every [`Trainable=yes`](/keys/trainable/) passenger to the transport's rank each time the transport is promoted or loses a rank; what the passenger had earned is lost. A passenger that boards later keeps its own rank until the next change. [Carrying rank between objects](/systems/veterancy/#carrying-rank-between-objects) covers the other cases. An Ares key.

```ini title="rulesmd.ini"
[MYFORTRESS] ; an OpenTopped VehicleType
InitialPayload.Types=E1
InitialPayload.Nums=4
Promote.IncludePassengers=yes
```
