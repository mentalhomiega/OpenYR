---
key: HunterSeeker.AscentSpeed
summary: "Leptons this hunter seeker climbs each frame to a higher flight level after lift-off."
see_also: [HunterSeekerAscentSpeed, HunterSeeker, "system:superweapons"]
when_omitted:
  kind: computed
  note: '`[General]` `HunterSeekerAscentSpeed`.'
---

`HunterSeeker.AscentSpeed` is an Ares key for a vehicle type with [`HunterSeeker=yes`](/keys/hunterseeker/) on the Fly locomotor. It sets how many leptons this type climbs each frame to a higher flight level once it has lifted off, in place of [`HunterSeekerAscentSpeed`](/keys/hunterseekerascentspeed/), whose page describes the movement. A value below 0 leaves the `[General]` setting in charge.

```ini title="rulesmd.ini"
[MYHUNTER] ; a VehicleType
HunterSeeker=yes
HunterSeeker.AscentSpeed=20
```
