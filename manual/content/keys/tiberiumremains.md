---
key: TiberiumRemains
summary: "Leaves tiberium around the spot where an object of this type is destroyed."
see_also: [TiberiumHeal, TiberiumHealEnabled, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`TiberiumHeal` when `[General]` `TiberiumHealEnabled=yes`, else no."
---

`TiberiumRemains` is an Ares key for an infantry, vehicle or aircraft type. With yes, an object of this type that is destroyed leaves a small patch of tiberium in up to five of the eight cells around it, in the cells that can take tiberium, starting with the cell to the north and going clockwise. The patches are of the tiberium in the cell where it died, or of the first tiberium type when that cell holds none; the Ares documentation does not say which tiberium it leaves.

```ini title="rulesmd.ini"
[VISC_LRG] ; a VehicleType
TiberiumRemains=yes
```
