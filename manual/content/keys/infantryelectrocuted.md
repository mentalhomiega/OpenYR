---
key: InfantryElectrocuted
summary: The animation left where a warhead with InfDeath=5 kills an infantryman.
see_also: [InfDeath]
when_omitted:
  kind: inherited
  note: Under Ares rules the animation named ELECTRO, and without one or under other rules the second entry of [Animations].
---

`InfantryElectrocuted` is an Ares key in `[AudioVisual]`. When a warhead with [`InfDeath=5`](/keys/infdeath/) kills an infantryman, or a laser fence does, this animation plays at his position and the soldier is removed at once. With the key unset, rules that declare `[ArmorTypes]` look for an animation named `ELECTRO`, and otherwise, as without Ares rules, the second entry of `[Animations]` plays.

```ini title="rulesmd.ini"
[AudioVisual]
InfantryElectrocuted=MYSHOCK ; an AnimType registered in [Animations]
```
