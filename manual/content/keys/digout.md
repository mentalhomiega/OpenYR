---
key: DigOut
summary: The animation a tunneling vehicle of this type plays as it digs out, in place of Dig.
see_also: [Dig, DigOutSound, Locomotor]
when_omitted:
  kind: inherited
  note: "[AudioVisual] Dig."
---

`DigOut` names the animation a vehicle of this type with the tunnel [`Locomotor`](/keys/locomotor/) creates at the third point [`Dig`](/keys/dig/) lists, as the vehicle comes back within 50 leptons of ground level. The other points keep their own animation. An Ares key.

```ini title="rulesmd.ini"
[MOLE] ; example VehicleType
DigOut=MYDIGOUT ; an AnimType registered in [Animations]
```
