---
key: WeaponType
summary: The WeaponType a missile silo launches for a repeating missile superweapon.
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: none
---

A silo launching a repeating `Type=MultiMissile` or `Type=ChemMissile` superweapon builds the missile from the WeaponType that the ordering weapon's section names here. With a [`NukeMaker=yes`](/keys/nukemaker/) warhead, the missile is a carrier and takes this weapon's `Damage=`. Otherwise [`SW.Damage=`](/keys/sw.damage/) and [`SW.Warhead=`](/keys/sw.warhead/) replace the weapon's damage and warhead. The weapon's `Speed=` is not used.

A section without `WeaponType=` launches the weapon [`Nuke.Payload=`](/keys/nuke.payload/#scope-superweapontype) names. With neither, the silo launches nothing.

No other use of a superweapon reads this key. A one-time missile, granted by a crate or by [Add 1-time special weapon](/mapping/actions/taction-1-special/), and a [`Nuke.SiloLaunch=no`](/keys/nuke.silolaunch/) multi missile fly in without a silo. They drop `Nuke.Payload=` or the weapon `NukePayload`, or for a chem missile the weapon `ChemLauncher`. [The missile launch](/systems/superweapons/#multi-missile-and-chem-missile) covers both.
