---
key: RelativeDamage.Terrain
summary: "The percentage a RelativeDamage warhead takes from a terrain object such as a tree."
see_also: [RelativeDamage, Wood]
when_omitted:
  kind: value
  value: "0, so a terrain object takes no damage"
---

A percentage from -100 to 100, cut to that range when read. A [`RelativeDamage=yes`](/keys/relativedamage/) warhead takes this share of a terrain object's full `Strength=` when the value is above 0, and the same share of its current strength when the value is below 0, in place of the damage the shot carries. With `0`, the hit does no damage. The share is rounded down, and the object's armor still applies. As with any warhead, only a [`Wood=yes`](/keys/wood/) warhead hurts terrain objects at all. An Ares key.

```ini title="rulesmd.ini"
[MadWH] ; example WarheadType
RelativeDamage=yes
Wood=yes
RelativeDamage.Terrain=50
```
