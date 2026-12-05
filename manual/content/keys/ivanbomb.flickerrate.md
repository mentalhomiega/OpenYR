---
key: IvanBomb.FlickerRate
summary: "How many frames each of the two flicker images of this weapon's bomb icon shows."
see_also: [IvanIconFlickerRate, "IvanBomb.Image", "system:ivan-bombs"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] IvanIconFlickerRate."
---

`IvanBomb.FlickerRate` replaces [`IvanIconFlickerRate`](/keys/ivaniconflickerrate/) for the icon over an object carrying a bomb this weapon planted. With `0` the icon does not flicker: every frame of its blocks shows in turn, spread evenly over the bomb's delay, and the last stays once the delay is over. An odd last frame is still not used. A value below `0` keeps the `[CombatDamage]` value. An Ares key.

```ini title="rulesmd.ini"
[MYBOMB] ; an IvanBomb weapon
IvanBomb.FlickerRate=0
```
