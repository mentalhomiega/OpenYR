---
key: Nuke.Payload
scope: superweapontype
summary: "Names the weapon a missile weapon drops on its target."
see_also: ["system:superweapons"]
when_omitted:
  kind: computed
  note: "The `NukePayload` weapon"
---

The weapon section that falls on the target of a `Type=MultiMissile` weapon, in place of `NukePayload`. A silo launches the [`WeaponType=`](/keys/weapontype/) missile, and that missile drops this weapon when its warhead sets [`NukeMaker=yes`](/keys/nukemaker/). A weapon with no `WeaponType=` sends this weapon up from the silo, so give a silo weapon both keys. A one-time weapon, or one with [`Nuke.SiloLaunch=no`](/keys/nuke.silolaunch/), drops this weapon from above the target without a silo.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
Nuke.Payload=NukePayload
```

See [Multi missile and chem missile](/systems/superweapons/#multi-missile-and-chem-missile).
