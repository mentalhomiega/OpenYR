---
key: HunterSeeker.DescentSpeed
summary: "Leptons this hunter seeker drops each frame to a lower flight level."
see_also: [HunterSeekerDescentSpeed, HunterSeeker, "system:superweapons"]
when_omitted:
  kind: computed
  note: '`[General]` `HunterSeekerDescentSpeed`.'
---

`HunterSeeker.DescentSpeed` is an Ares key for a vehicle type with [`HunterSeeker=yes`](/keys/hunterseeker/) on the Fly locomotor. It sets how many leptons this type drops each frame to a lower flight level, in place of [`HunterSeekerDescentSpeed`](/keys/hunterseekerdescentspeed/), whose page describes the movement. A value below 0 leaves the `[General]` setting in charge.

```ini title="rulesmd.ini"
[MYHUNTER] ; a VehicleType
HunterSeeker=yes
HunterSeeker.DescentSpeed=20
```
