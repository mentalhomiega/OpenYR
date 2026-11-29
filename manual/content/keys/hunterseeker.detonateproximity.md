---
key: HunterSeeker.DetonateProximity
summary: "How close, in leptons, this hunter seeker gets to its target before it goes off."
see_also: [HunterSeekerDetonateProximity, HunterSeeker, "system:superweapons"]
when_omitted:
  kind: computed
  note: '`[General]` `HunterSeekerDetonateProximity`.'
---

`HunterSeeker.DetonateProximity` is an Ares key for a vehicle type with [`HunterSeeker=yes`](/keys/hunterseeker/) on the Fly locomotor. It sets how far, in leptons, this type has to be from its target, measured flat on the map, for it to go off, in place of [`HunterSeekerDetonateProximity`](/keys/hunterseekerdetonateproximity/), whose page describes the movement. A value below 0 leaves the `[General]` setting in charge.

```ini title="rulesmd.ini"
[MYHUNTER] ; a VehicleType
HunterSeeker=yes
HunterSeeker.DetonateProximity=20
```
