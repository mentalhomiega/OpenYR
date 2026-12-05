---
key: HunterSeeker.DescendProximity
summary: "How close, in leptons, this hunter seeker gets to its target before it starts to come down."
see_also: [HunterSeekerDescendProximity, HunterSeeker, "system:superweapons"]
when_omitted:
  kind: computed
  note: '`[General]` `HunterSeekerDescendProximity`.'
---

`HunterSeeker.DescendProximity` is an Ares key for a vehicle type with [`HunterSeeker=yes`](/keys/hunterseeker/) on the Fly locomotor. It sets how far, in leptons, this type has to be from its target, measured flat on the map, for it to start coming down toward it, in place of [`HunterSeekerDescendProximity`](/keys/hunterseekerdescendproximity/), whose page describes the movement. A value below 0 leaves the `[General]` setting in charge.

```ini title="rulesmd.ini"
[MYHUNTER] ; a VehicleType
HunterSeeker=yes
HunterSeeker.DescendProximity=20
```
