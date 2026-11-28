---
key: DigIn
summary: The animation a tunneling vehicle of this type plays as it digs in, in place of Dig.
see_also: [Dig, DigInSound, Locomotor]
when_omitted:
  kind: inherited
  note: "[AudioVisual] Dig."
---

`DigIn` names the animation a vehicle of this type with the tunnel [`Locomotor`](/keys/locomotor/) creates at the first two points [`Dig`](/keys/dig/) lists, as the vehicle starts to dig in and as it starts to sink. The other points keep their own animation. An Ares key.

```ini title="rulesmd.ini"
[MOLE] ; example VehicleType
DigIn=MYDIGIN ; an AnimType registered in [Animations]
```
