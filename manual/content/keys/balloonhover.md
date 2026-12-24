---
key: BalloonHover
summary: "Keeps a jumpjet type in the air when it stops, and shields it from the psychic dominator."
see_also: [ImmuneToPsionics, "system:superweapons"]
when_omitted:
  kind: value
  value: "no"
---

A jumpjet object whose type sets `BalloonHover=yes` stays in the air once it has flown. It takes off when it is given a destination, and one that is placed without orders stays on the ground until then. A vehicle climbs straight up to half its [`JumpjetHeight`](/keys/jumpjetheight/) before it turns and sets off, where other jumpjets climb to a quarter. It flies to the exact cell it is sent to, over a structure if need be, and hovers there instead of landing. Stopping it while it moves glides it to the middle of a nearby cell, where it hovers at the height it keeps above the terrain and structures under it, as it does in flight. An ion storm still destroys it, as it does any airborne jumpjet. The Rocketeer, the Floating Disc and the Cosmonaut set it.

A BalloonHover type whose selected weapon fires a vertical projectile, such as the Kirov's bombs, flies onto its target and keeps it. It bombs the target until the target is destroyed, and it does not search for a firing spot as other units do.

A BalloonHover object that hovers over a cell inside the playable area counts as having entered it, so computer units can target it and it can be selected.

The psychic dominator does not take over an object whose type is `BalloonHover=yes`. The object still takes the blast's damage.

Every structure refuses the enter request of a `BalloonHover=yes` object, so such an object cannot dock at a depot or be taken in by a hospital, armory or bio reactor.

```ini title="rulesmd.ini"
[MYHOVERER] ; example VehicleType with the jumpjet locomotor
Locomotor={92612C46-F71F-11d1-AC9F-006008055BB5}
BalloonHover=yes
```
