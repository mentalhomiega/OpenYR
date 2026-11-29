---
key: TiberiumHealEnabled
summary: "Lets objects that heal on tiberium mend while they stand on it."
see_also: [TiberiumHeal, Heal.Delay, TiberiumRemains, "system:tiberium"]
when_omitted:
  kind: value
  value: "no"
---

`TiberiumHealEnabled` in `[General]` is an Ares key. With yes, an infantryman, vehicle or aircraft whose type has [`TiberiumHeal=yes`](/keys/tiberiumheal/#scope-aircrafttype), or that has the `TIBERIUM_HEAL` veteran ability, mends while it stands on or moves over a tiberium cell. It mends one step every [`Heal.Delay`](/keys/heal.delay/) minutes of game time, counted from the start of the game rather than from when it reached the tiberium, up to its full strength.

An object on a bridge or more than [`HoverHeight`](/keys/hoverheight/) above the ground does not mend. The setting also makes [`TiberiumRemains`](/keys/tiberiumremains/) default to `TiberiumHeal`.

```ini title="rulesmd.ini"
[General]
TiberiumHealEnabled=yes
```
