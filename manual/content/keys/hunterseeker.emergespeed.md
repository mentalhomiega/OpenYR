---
key: HunterSeeker.EmergeSpeed
summary: "Leptons this hunter seeker climbs each frame while it lifts off."
see_also: [HunterSeekerEmergeSpeed, HunterSeeker, "system:superweapons"]
when_omitted:
  kind: computed
  note: '`[General]` `HunterSeekerEmergeSpeed`.'
---

`HunterSeeker.EmergeSpeed` is an Ares key for a vehicle type with [`HunterSeeker=yes`](/keys/hunterseeker/) on the Fly locomotor. It sets how many leptons this type climbs each frame while it lifts off, in place of [`HunterSeekerEmergeSpeed`](/keys/hunterseekeremergespeed/), whose page describes the movement. A value below 0 leaves the `[General]` setting in charge.

```ini title="rulesmd.ini"
[MYHUNTER] ; a VehicleType
HunterSeeker=yes
HunterSeeker.EmergeSpeed=20
```
