---
key: ForceWeapon.InRange.TechnoOnly
scope: aircrafttype
summary: "With no, the ForceWeapon.InRange and ForceAAWeapon.InRange lists also apply when the object targets a cell."
see_also: ["system:forced-weapons"]
when_omitted:
  kind: inherited
  note: "[General] ForceWeapon.InRange.TechnoOnly, which is yes by default."
---

With `yes`, the distance lists apply only against an infantry, vehicle, aircraft or structure. With `no`, they also apply to any other target, such as a cell under a force-fire order. See [Distance lists](/systems/forced-weapons/#distance-lists).
