---
key: OverlayExplodeThreshold
summary: "The blast damage an Explodes=yes overlay withstands before it goes off."
see_also: [Explodes, BarrelExplode, AmmoCrateDamage]
when_omitted:
  kind: value
  value: "0"
---

`OverlayExplodeThreshold` in `[General]` is an Ares key. An overlay type with [`Explodes=yes`](/keys/explodes/#scope-overlaytype), such as an explosive barrel, goes off only when a blast in its cell is stronger than this, as the blast's damage before armor counts; a weaker blast leaves it standing. At 0, the default, any blast sets it off, as without Ares.

```ini title="rulesmd.ini"
[General]
OverlayExplodeThreshold=150
```
