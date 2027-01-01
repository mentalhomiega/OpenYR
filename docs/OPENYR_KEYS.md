# Keys OpenYR reads and gamemd does not

OpenYR reads the INI keys listed here, and Yuri's Revenge (`gamemd.exe`) does
not. A mod or map that sets one of them behaves differently in OpenYR, and the
original game ignores it.

Each key links to its page in the manual, which owns the details. The default
and the effect come from that page. In the tables, `rules.ini`, `art.ini` and
`ra2md.ini` stand for `rulesmd.ini`, `artmd.ini` and `RA2MD.INI`. A key that
appears under two headings, such as `AttachEffect.Duration`, is read in both
places.

We build this page with `python manual/tools/openyr_keys.py` from the manual's
key catalog and change records. Do not edit it by hand.

## How we pick the keys

A key is listed when a change record in `manual/changes/` adds it and
`manual/tools/openyr_keys.yaml` says gamemd does not read it. That file holds a
decision for each record. A record whose name starts with `yr-` ports gamemd
behavior, so its keys stay out. A record whose keys we could not place is also
left out until someone who knows the gamemd rules decides it;
`python manual/tools/openyr_keys.py --report` lists those records.

Each decision rests on what the change record says, not on a check of gamemd.
If a listed key turns out to be one gamemd reads, move its record to
`gamemd_records` in `openyr_keys.yaml`.

The From column says where a key comes from:

| From | Meaning |
| --- | --- |
| OpenYR | We added the key. |
| OpenTS | OpenTS added the key before or alongside our fork. |
| Ares, Phobos | We read the key as the Ares or Phobos documentation describes it. |

## Contents

- [Rules](#rules): 1958 entries
- [Art](#art): 120 entries
- [Client settings](#client-settings): 102 entries
- [UI.INI](#uiini): 54 entries
- [Other game files](#other-game-files): 17 entries
- [SPAWN.INI](#spawnini): 68 entries
- [OPENTS.INI and the launcher](#opentsini-and-the-launcher): 58 entries

## Rules

Example:

```ini
[AudioVisual]
VoxelSpecularStrength=3      ; 0 or less turns the highlight off
VoxelShadeScale=16
VoxelSpecularFromView=no

[General]
LargeSidebarStrips=yes       ; keep the 225-cameo sidebar strip

[HTNK]                       ; a unit type
WreckReleasesPassengers=yes
Bounty=yes
Bounty.Value=200
```

### AircraftType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Carryall.SizeLimit`](../manual/content/keys/carryall.sizelimit.md) | -1, so a vehicle of any size | The largest Size of vehicle this carryall lifts. | Ares |
| [`CrashSpin`](../manual/content/keys/crashspin--aircrafttype.md) | `yes` | `CrashSpin` is an Ares key. | Ares |
| [`ExtendedAircraftMissions`](../manual/content/keys/extendedaircraftmissions--aircrafttype.md) | the [General] value | Turns on the extended flight behaviour of an airport-bound aircraft of this type. | Phobos |
| [`ExtendedAircraftMissions.EarlyDescend`](../manual/content/keys/extendedaircraftmissions.earlydescend--aircrafttype.md) | the value of ExtendedAircraftMissions | An aircraft heading for its dock starts to descend before it is over the dock. | Phobos |
| [`ExtendedAircraftMissions.RearApproach`](../manual/content/keys/extendedaircraftmissions.rearapproach--aircrafttype.md) | the value of ExtendedAircraftMissions | An aircraft lands from behind its landing spot, flying in its landing direction. | Phobos |
| [`ExtendedAircraftMissions.SmoothMoving`](../manual/content/keys/extendedaircraftmissions.smoothmoving--aircrafttype.md) | the value of ExtendedAircraftMissions | An airport-bound aircraft on a move order heads for its dock once it is near its destination. | Phobos |
| [`ExtendedAircraftMissions.UnlandDamage`](../manual/content/keys/extendedaircraftmissions.unlanddamage--aircrafttype.md) | the [General] value | The damage an airport-bound aircraft takes every four frames while it is in the air with no dock to land at. | Phobos |
| [`Missile.Acceleration`](../manual/content/keys/missile.acceleration.md) | `0.0` | Speed the missile gains each frame while it climbs and cruises, never past the type's Speed. | Ares |
| [`Missile.Altitude`](../manual/content/keys/missile.altitude.md) | `0` | Height above the ground, in leptons, at which the missile stops climbing and starts to cruise. | Ares |
| [`Missile.BodyLength`](../manual/content/keys/missile.bodylength.md) | `0` | Distance in leptons from the missile's centre to its nose, where it explodes. | Ares |
| [`Missile.Cruise`](../manual/content/keys/missile.cruise--aircrafttype.md) | `no` | Makes a custom rocket fly as a cruise missile, so its raise-rate settings take effect. | Phobos |
| [`Missile.Custom`](../manual/content/keys/missile.custom.md) | `no` | Makes an aircraft type fly as a launched missile with its own Missile.* settings. | Ares |
| [`Missile.Damage`](../manual/content/keys/missile.damage.md) | `0` | Damage dealt where the missile explodes when its launcher is not elite. | Ares |
| [`Missile.EliteDamage`](../manual/content/keys/missile.elitedamage.md) | `0` | Damage dealt where the missile explodes when its launcher is elite. | Ares |
| [`Missile.EliteWarhead`](../manual/content/keys/missile.elitewarhead.md) | `none` | The warhead of a custom missile launched by an elite launcher. | Ares |
| [`Missile.EliteWeapon`](../manual/content/keys/missile.eliteweapon.md) | `none` | The weapon for the blast of a custom missile launched by an elite launcher. | Ares |
| [`Missile.LazyCurve`](../manual/content/keys/missile.lazycurve.md) | `no` | With yes the missile flies a ballistic arc whose pitch follows its distance to the target; with no it holds its pitch until the flat distance to the target is no more than its height, then dives. | Ares |
| [`Missile.PauseFrames`](../manual/content/keys/missile.pauseframes.md) | `0` | Frames the missile waits on its launcher before it starts to tilt. | Ares |
| [`Missile.PitchFinal`](../manual/content/keys/missile.pitchfinal.md) | `0.0` | The pitch the missile reaches when the tilt ends and holds as it climbs, from 0.0 to 1.0. | Ares |
| [`Missile.PitchInitial`](../manual/content/keys/missile.pitchinitial.md) | `0.0` | The pitch the missile starts tilting from, from 0.0 (level) to 1.0 (straight up). | Ares |
| [`Missile.RaiseRate`](../manual/content/keys/missile.raiserate.md) | `0.0` | Read from the rules, but nothing in the flight uses it. | Ares |
| [`Missile.TakeOffAnim`](../manual/content/keys/missile.takeoffanim.md) | `V3TAKOFF` | The animation a missile plays where it takes off. | Ares |
| [`Missile.TakeOffSeparation`](../manual/content/keys/missile.takeoffseparation--aircrafttype.md) | `24` | Frames between the trail-smoke animations a cruise missile leaves while climbing. | Phobos |
| [`Missile.TiltFrames`](../manual/content/keys/missile.tiltframes.md) | `0` | Frames the missile takes to tilt from Missile.PitchInitial to Missile.PitchFinal before it climbs. | Ares |
| [`Missile.TrailerAnim`](../manual/content/keys/missile.traileranim.md) | `V3TRAIL` | The animation a missile leaves behind it as it flies. | Ares |
| [`Missile.TrailerSeparation`](../manual/content/keys/missile.trailerseparation.md) | `3` | Frames between the trail animations of a missile. | Ares |
| [`Missile.TurnRate`](../manual/content/keys/missile.turnrate.md) | `0.0` | How much the missile changes its pitch each frame once it has levelled off. | Ares |
| [`Missile.Type`](../manual/content/keys/missile.type--aircrafttype.md) | `none` | Read with the other Missile. keys; nothing uses it. | Ares |
| [`Missile.Warhead`](../manual/content/keys/missile.warhead.md) | `none` | The warhead of a custom missile launched by a launcher that is not elite. | Ares |
| [`Missile.Weapon`](../manual/content/keys/missile.weapon.md) | `none` | A weapon whose bullet makes the blast of a custom missile in place of its damage and warhead. | Ares |
| [`Promote.EliteType`](../manual/content/keys/promote.elitetype--aircrafttype.md) | none, so the aircraft keeps its type | The type an infantryman, vehicle or aircraft of this type becomes when it is promoted to elite. | Ares |
| [`Promote.VeteranType`](../manual/content/keys/promote.veterantype--aircrafttype.md) | none, so the aircraft keeps its type | The type an infantryman, vehicle or aircraft of this type becomes when it is promoted to veteran. | Ares |
| [`ReloadRate`](../manual/content/keys/reloadrate--aircrafttype.md) | unset, so the aircraft reloads on the pad's [General] ReloadRate passes | The interval between the ammunition points a rearming building hands an object docked with it. | Ares |
| [`Smoke.Anim`](../manual/content/keys/smoke.anim.md) | `SGRYSMK1` | The animation a badly damaged or crashing aircraft of this type leaves behind it. | Ares |
| [`Smoke.ChanceDead`](../manual/content/keys/smoke.chancedead.md) | `80` | The odds in percent each frame that a crashing aircraft of this type creates a smoke animation. | Ares |
| [`Smoke.ChanceRed`](../manual/content/keys/smoke.chancered.md) | `10` | The odds in percent each frame that a badly damaged aircraft of this type creates a smoke animation. | Ares |

### AttachEffectType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AffectsTarget`](../manual/content/keys/affectstarget.md) | `all` | The kinds of object the effect can be attached to. | Phobos |
| [`AffectTypes`](../manual/content/keys/affecttypes.md) | `none` | The only object types the effect can be attached to. | Phobos |
| [`Animation`](../manual/content/keys/animation.md) | `none` | An animation that loops on the object while the effect works. | Phobos |
| [`Animation.HideIfAttachedWith`](../manual/content/keys/animation.hideifattachedwith--attacheffecttype.md) | `none` | Effect types whose presence on the object hides this effect’s animation. | Phobos |
| [`Animation.OfflineAction`](../manual/content/keys/animation.offlineaction.md) | `Hides` | What happens to the animation while a Powered effect has no power. | Phobos |
| [`Animation.ResetOnReapply`](../manual/content/keys/animation.resetonreapply.md) | `no` | With yes, the effect's animation starts over each time the effect is attached again. | Phobos |
| [`Animation.TemporalAction`](../manual/content/keys/animation.temporalaction.md) | `None` | What happens to the animation while a temporal weapon warps the object out. | Phobos |
| [`Animation.UseInvokerAsOwner`](../manual/content/keys/animation.useinvokerasowner.md) | `no` | With yes, the effect's animation belongs to the invoker's house instead of the object's owner. | Phobos |
| [`ArmorMultiplier`](../manual/content/keys/armormultiplier.md) | `1` | A divisor for the damage the object takes while the effect works. | Phobos |
| [`ArmorMultiplier.AffectsHouse`](../manual/content/keys/armormultiplier.affectshouse.md) | `all` | Whose hits the effect's ArmorMultiplier applies to, judged from the attacking house toward the object's owner. | Phobos |
| [`ArmorMultiplier.AllowWarheads`](../manual/content/keys/armormultiplier.allowwarheads.md) | `none` | The only warheads whose hits the effect's ArmorMultiplier applies to. | Phobos |
| [`ArmorMultiplier.Chance`](../manual/content/keys/armormultiplier.chance.md) | `1` | The chance, from 0 to 1, that the effect's ArmorMultiplier applies to a hit. | Phobos |
| [`ArmorMultiplier.Delay`](../manual/content/keys/armormultiplier.delay.md) | `0` | Frames after the effect's ArmorMultiplier applies to a hit before it can apply again. | Phobos |
| [`ArmorMultiplier.DisallowWarheads`](../manual/content/keys/armormultiplier.disallowwarheads.md) | `none` | Warheads whose hits the effect's ArmorMultiplier does not apply to. | Phobos |
| [`ArmorMultiplier.HitAnim`](../manual/content/keys/armormultiplier.hitanim.md) | `none` | Animations, one picked at random, that play at the object each time the effect's ArmorMultiplier applies to a hit. | Phobos |
| [`Cloakable`](../manual/content/keys/cloakable--attacheffecttype.md) | `no` | With yes, the object can cloak itself while the effect works. | Phobos |
| [`Crit.AllowWarheads`](../manual/content/keys/crit.allowwarheads.md) | `none` | The only warheads whose critical hit chance the effect changes. | Phobos |
| [`Crit.DisallowWarheads`](../manual/content/keys/crit.disallowwarheads.md) | `none` | Warheads whose critical hit chance the effect does not change. | Phobos |
| [`Crit.ExtraChance`](../manual/content/keys/crit.extrachance.md) | `0` | A chance, from 0 to 1, added to the critical hit chance of the object's warheads while the effect works. | Phobos |
| [`Crit.Multiplier`](../manual/content/keys/crit.multiplier.md) | `1` | A multiplier for the critical hit chance of the object's warheads while the effect works. | Phobos |
| [`Cumulative`](../manual/content/keys/cumulative.md) | `no` | With yes, each attach adds another instance of the effect instead of restarting the one the object has. | Phobos |
| [`Cumulative.MaxCount`](../manual/content/keys/cumulative.maxcount.md) | `-1` | The most instances of a cumulative effect an object can hold. | Phobos |
| [`CumulativeAnimations`](../manual/content/keys/cumulativeanimations--attacheffecttype.md) | `none` | The animations of a cumulative effect, chosen by the number of active instances. | Phobos |
| [`CumulativeAnimations.CountIncrement`](../manual/content/keys/cumulativeanimations.countincrement--attacheffecttype.md) | `1` | The number of active instances that moves a cumulative animation on to the next in the list. | Phobos |
| [`CumulativeAnimations.RestartOnChange`](../manual/content/keys/cumulativeanimations.restartonchange--attacheffecttype.md) | `yes` | With yes, a new cumulative animation starts from its first frame. | Phobos |
| [`DisableWeapons`](../manual/content/keys/disableweapons.md) | `no` | With yes, the object cannot fire while the effect works. | Phobos |
| [`DiscardOn`](../manual/content/keys/discardon.md) | `none` | Conditions that end the attached effect early. | Phobos |
| [`DiscardOn.AIMissions`](../manual/content/keys/discardon.aimissions.md) | DiscardOn.Missions | Missions during which an effect with DiscardOn=mission is discarded on an object of a house no player controls. | Phobos |
| [`DiscardOn.Ammo.MaximumAmount`](../manual/content/keys/discardon.ammo.maximumamount.md) | `-1` | The most ammunition at which DiscardOn=ammo ends the effect. | Phobos |
| [`DiscardOn.Ammo.MinimumAmount`](../manual/content/keys/discardon.ammo.minimumamount.md) | `-1` | The least ammunition at which DiscardOn=ammo ends the effect. | Phobos |
| [`DiscardOn.ConsiderHarvestingAsStationary`](../manual/content/keys/discardon.considerharvestingasstationary--attacheffecttype.md) | [General] DiscardOn.ConsiderHarvestingAsStationary, which is yes by default | With yes, a harvesting object counts as stationary; with no, it counts as harvesting. | Phobos |
| [`DiscardOn.Firing.Count`](../manual/content/keys/discardon.firing.count.md) | `1` | The shots after which DiscardOn=firing ends the effect. | Phobos |
| [`DiscardOn.Health.AbovePercent`](../manual/content/keys/discardon.health.abovepercent.md) | `-1` | The share of health, from 0 to 1, an object must be above for DiscardOn=health to end the effect. | Phobos |
| [`DiscardOn.Health.BelowPercent`](../manual/content/keys/discardon.health.belowpercent.md) | `-1` | The highest share of health, from 0 to 1, at which DiscardOn=health ends the effect. | Phobos |
| [`DiscardOn.LandTypes`](../manual/content/keys/discardon.landtypes.md) | `none` | Land types on which an effect with DiscardOn=landtype is discarded. | Phobos |
| [`DiscardOn.Missions`](../manual/content/keys/discardon.missions.md) | `none` | Missions during which an effect with DiscardOn=mission is discarded. | Phobos |
| [`DiscardOn.MoveBasedOnDestination`](../manual/content/keys/discardon.movebasedondestination--attacheffecttype.md) | [General] DiscardOn.MoveBasedOnDestination, which is no by default | With yes, an object counts as moving for DiscardOn=move and stationary while it has a destination, even when it stands. | Phobos |
| [`DiscardOn.OwnerChange.ComputerToHuman`](../manual/content/keys/discardon.ownerchange.computertohuman.md) | `yes` | Whether DiscardOn=ownerchange ends the effect when a computer player's object passes to a human player. | Phobos |
| [`DiscardOn.OwnerChange.HumanToComputer`](../manual/content/keys/discardon.ownerchange.humantocomputer.md) | `yes` | Whether DiscardOn=ownerchange ends the effect when a human player's object passes to a computer player. | Phobos |
| [`DiscardOn.OwnerChange.IgnoreRevertOnExit`](../manual/content/keys/discardon.ownerchange.ignorerevertonexit--attacheffecttype.md) | `no` | Ignores the owner change caused by a passenger reverting to its own house when it leaves a transport. | Phobos |
| [`DiscardOn.RangeOverride`](../manual/content/keys/discardon.rangeoverride.md) | The range of the weapon the object would use on its target | The distance in cells that DiscardOn=inrange and outofrange compare with the distance to the object's target. | Phobos |
| [`DiscardOn.ReceivedDamage.AffectsHouse`](../manual/content/keys/discardon.receiveddamage.affectshouse.md) | `all` | Whose hits count for DiscardOn=receiveddamage, judged from the object's owner. | Phobos |
| [`DiscardOn.ReceivedDamage.Count`](../manual/content/keys/discardon.receiveddamage.count.md) | `1` | The damaging hits after which DiscardOn=receiveddamage ends the effect. | Phobos |
| [`DiscardOn.Sequences`](../manual/content/keys/discardon.sequences.md) | `none` | Infantry sequences that discard an effect with DiscardOn=sequence. | Phobos |
| [`DiscardOn.Sequences.Immediate`](../manual/content/keys/discardon.sequences.immediate--attacheffecttype.md) | [General] DiscardOn.Sequences.Immediate, which is yes by default | With yes, the effect is discarded while the infantryman plays a listed sequence; with no, when a listed sequence ends. | Phobos |
| [`Duration`](../manual/content/keys/duration--attacheffecttype.md) | `0` | Frames the attached effect lasts; a negative value lasts until the effect is removed. | Phobos |
| [`Duration.ApplyArmorMultOnTarget`](../manual/content/keys/duration.applyarmormultontarget.md) | `no` | With yes, the effect's duration is divided by the armor multiplier of the object it goes on. | Phobos |
| [`Duration.ApplyFirepowerMult`](../manual/content/keys/duration.applyfirepowermult.md) | `no` | With yes, the effect's duration is multiplied by its invoker's firepower multiplier. | Phobos |
| [`ExpireWeapon`](../manual/content/keys/expireweapon.md) | `none` | A weapon that goes off at the object when the effect ends. | Phobos |
| [`ExpireWeapon.CumulativeOnlyOnce`](../manual/content/keys/expireweapon.cumulativeonlyonce.md) | `no` | With yes, a cumulative effect fires its ExpireWeapon once for all its instances. | Phobos |
| [`ExpireWeapon.TriggerOn`](../manual/content/keys/expireweapon.triggeron.md) | `expire` | The reasons for ending that fire the ExpireWeapon. | Phobos |
| [`ExpireWeapon.UseInvokerAsOwner`](../manual/content/keys/expireweapon.useinvokerasowner.md) | `no` | With yes, the ExpireWeapon belongs to the effect's invoker instead of the object. | Phobos |
| [`FirepowerMultiplier`](../manual/content/keys/firepowermultiplier.md) | `1` | A multiplier for the damage of the object's weapons while the effect works. | Phobos |
| [`ForceDecloak`](../manual/content/keys/forcedecloak.md) | `no` | With yes, the effect uncloaks the object and keeps it from cloaking while it works. | Phobos |
| [`Groups`](../manual/content/keys/groups.md) | `none` | Names of groups the effect type belongs to, for AttachEffect.RemoveGroups. | Phobos |
| [`IgnoreTypes`](../manual/content/keys/ignoretypes.md) | `none` | Object types the effect is never attached to. | Phobos |
| [`LaserTrail.Type`](../manual/content/keys/lasertrail.type.md) | `none` | A laser trail type the object draws from its centre while it holds the effect. | Phobos |
| [`PenetratesForceShield`](../manual/content/keys/penetratesforceshield.md) | PenetratesIronCurtain | Whether the effect can be attached to a force-shielded object. | Phobos |
| [`PenetratesIronCurtain`](../manual/content/keys/penetratesironcurtain.md) | `no` | With yes, the effect can be attached to an object under the Iron Curtain. | Phobos |
| [`Powered`](../manual/content/keys/powered--attacheffecttype.md) | `no` | With yes, the attached effect does nothing while its object is shut down, stunned by an EMP or a structure without power. | Phobos |
| [`ReflectDamage`](../manual/content/keys/reflectdamage.md) | `no` | With yes, damage the object takes while the effect works is dealt back to the object that dealt it. | Phobos |
| [`ReflectDamage.AffectsHouse`](../manual/content/keys/reflectdamage.affectshouse.md) | `all` | The attacking houses whose damage the effect reflects, judged from the house the reflected damage comes from. | Phobos |
| [`ReflectDamage.AffectsHouses`](../manual/content/keys/reflectdamage.affectshouses.md) | `all` | The older Phobos name of ReflectDamage.AffectsHouse. | Phobos |
| [`ReflectDamage.Chance`](../manual/content/keys/reflectdamage.chance.md) | `1` | The chance, from 0 to 1, that the effect reflects a hit. | Phobos |
| [`ReflectDamage.Delay`](../manual/content/keys/reflectdamage.delay.md) | `0` | Frames after a reflected hit before the effect reflects again. | Phobos |
| [`ReflectDamage.Multiplier`](../manual/content/keys/reflectdamage.multiplier.md) | `1` | The share of the damage taken that is dealt back. | Phobos |
| [`ReflectDamage.Override`](../manual/content/keys/reflectdamage.override.md) | `none` | A fixed damage dealt back on each reflected hit, in place of the damage taken times ReflectDamage.Multiplier. | Phobos |
| [`ReflectDamage.UseInvokerAsOwner`](../manual/content/keys/reflectdamage.useinvokerasowner.md) | `no` | With yes, reflected damage comes from the effect's invoker instead of the object. | Phobos |
| [`ReflectDamage.Warhead`](../manual/content/keys/reflectdamage.warhead.md) | The C4Warhead of the rules | The warhead that deals reflected damage. | Phobos |
| [`ReflectDamage.Warhead.Detonate`](../manual/content/keys/reflectdamage.warhead.detonate.md) | `no` | With yes, reflected damage goes off at the attacker as a warhead burst; with no, the attacker takes it directly. | Phobos |
| [`RevengeWeapon`](../manual/content/keys/revengeweapon--attacheffecttype.md) | `none` | A weapon set off on the object that destroys the object while the effect works. | Phobos |
| [`RevengeWeapon.AffectsHouse`](../manual/content/keys/revengeweapon.affectshouse--attacheffecttype.md) | `all` | The houses whose objects set off the effect's RevengeWeapon, judged from the house the weapon belongs to. | Phobos |
| [`RevengeWeapon.AffectsHouses`](../manual/content/keys/revengeweapon.affectshouses--attacheffecttype.md) | `all` | The older Phobos name of RevengeWeapon.AffectsHouse. | Phobos |
| [`RevengeWeapon.UseInvokerAsOwner`](../manual/content/keys/revengeweapon.useinvokerasowner.md) | `no` | With yes, the effect's RevengeWeapon belongs to the effect's invoker instead of the object. | Phobos |
| [`ROFMultiplier`](../manual/content/keys/rofmultiplier.md) | `1` | A multiplier for the time the object takes to reload while the effect works. | Phobos |
| [`ROFMultiplier.ApplyOnCurrentTimer`](../manual/content/keys/rofmultiplier.applyoncurrenttimer.md) | `yes` | Whether the ROFMultiplier also changes a reload in progress when the effect starts working. | Phobos |
| [`SpeedMultiplier`](../manual/content/keys/speedmultiplier.md) | `1` | A multiplier for the object's speed while the effect works. | Phobos |
| [`Tint.Color`](../manual/content/keys/tint.color--attacheffecttype.md) | no tint | The red, green and blue amounts added to the object’s colours while the effect is active. | Phobos |
| [`Tint.Cumulative`](../manual/content/keys/tint.cumulative--attacheffecttype.md) | `yes` | With yes, every active instance of a cumulative effect adds its tint. | Phobos |
| [`Tint.Intensity`](../manual/content/keys/tint.intensity--attacheffecttype.md) | `0` | The amount added to the object’s brightness while the effect is active. | Phobos |
| [`Tint.VisibleToHouses`](../manual/content/keys/tint.visibletohouses--attacheffecttype.md) | `all` | The houses, seen from the local player, whose objects show the tint. | Phobos |
| [`Unkillable`](../manual/content/keys/unkillable.md) | `no` | With yes, a hit that would destroy the object leaves it with 1 point of strength while the effect works. | Phobos |
| [`WeaponRange.AllowWeapons`](../manual/content/keys/weaponrange.allowweapons.md) | `none` | The only weapons whose range the effect changes. | Phobos |
| [`WeaponRange.DisallowWeapons`](../manual/content/keys/weaponrange.disallowweapons.md) | `none` | Weapons whose range the effect does not change. | Phobos |
| [`WeaponRange.ExtraRange`](../manual/content/keys/weaponrange.extrarange.md) | `0` | Cells added to the range of the object's weapons while the effect works. | Phobos |
| [`WeaponRange.Multiplier`](../manual/content/keys/weaponrange.multiplier.md) | `1` | A multiplier for the range of the object's weapons while the effect works. | Phobos |

### BannerType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`ClampToScreen`](../manual/content/keys/clamptoscreen--bannertype.md) | `yes` | Keeps the banner inside the visible area. | Phobos |
| [`CSF`](../manual/content/keys/csf--bannertype.md) | `none` | CSF entry shown as a text banner when no PCX or SHP is set. | Phobos |
| [`CSF.Background`](../manual/content/keys/csf.background--bannertype.md) | `no` | Draws a black background behind the text banner. | Phobos |
| [`CSF.Color`](../manual/content/keys/csf.color--bannertype.md) | The MessageTextColor of the side | RGB color of the text banner. | Phobos |
| [`CSF.VariableFormat`](../manual/content/keys/csf.variableformat--bannertype.md) | `none` | How a variable prints with the text: none, variable (value only), prefix or suffix. | Phobos |
| [`Delay`](../manual/content/keys/delay--bannertype.md) | `-1` | Frames before the banner shows again after a positive Duration. | Phobos |
| [`Duration`](../manual/content/keys/duration--bannertype.md) | `-1` | The frames a banner stays on the screen. | Phobos |
| [`Horizontal`](../manual/content/keys/horizontal--bannertype.md) | `center` | Horizontal anchor of the banner against its drawing point: left, center or right. | Phobos |
| [`PCX`](../manual/content/keys/pcx--bannertype.md) | `none` | PCX file shown as the banner. | Phobos |
| [`SHP`](../manual/content/keys/shp--bannertype.md) | `none` | SHP file shown as the banner when no PCX is set. | Phobos |
| [`SHP.Palette`](../manual/content/keys/shp.palette--bannertype.md) | `palette.pal` | Palette used to draw an SHP banner. | Phobos |
| [`SHP.RefreshAfterDelay`](../manual/content/keys/shp.refreshafterdelay--bannertype.md) | `no` | Restarts an SHP banner from its first frame after a Delay instead of resuming where it stopped. | Phobos |
| [`Vertical`](../manual/content/keys/vertical--bannertype.md) | `center` | Vertical anchor of the banner against its drawing point: top, center or bottom. | Phobos |

### BuildingType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Academy.AircraftVeterancy`](../manual/content/keys/academy.aircraftveterancy--buildingtype.md) | 0, so the structure gives no veterancy | The veterancy levels a structure gives new aircraft of its house. | Ares |
| [`Academy.BuildingVeterancy`](../manual/content/keys/academy.buildingveterancy--buildingtype.md) | 0, so the structure gives no veterancy | The veterancy levels a structure gives new structures of its house. | Ares |
| [`Academy.Ignore`](../manual/content/keys/academy.ignore--buildingtype.md) | `none` | The types a structure's Academy levels never reach. | Ares |
| [`Academy.InfantryVeterancy`](../manual/content/keys/academy.infantryveterancy--buildingtype.md) | 0, so the structure gives no veterancy | The veterancy levels a structure gives new soldiers and Organic vehicles of its house. | Ares |
| [`Academy.Types`](../manual/content/keys/academy.types--buildingtype.md) | none, so the levels reach every type | The types a structure's Academy levels are limited to. | Ares |
| [`Academy.VehicleVeterancy`](../manual/content/keys/academy.vehicleveterancy--buildingtype.md) | 0, so the structure gives no veterancy | The veterancy levels a structure gives new vehicles of its house. | Ares |
| [`Adjacent.Allowed`](../manual/content/keys/adjacent.allowed.md) | any structure that extends the build area | Lists the only structures beside which this one can be placed. | Phobos |
| [`Adjacent.Disallowed`](../manual/content/keys/adjacent.disallowed.md) | no structure is left out | Lists the structures whose surroundings do not count as build area for this one. | Phobos |
| [`Adjacent.Disallowed.Prohibit`](../manual/content/keys/adjacent.disallowed.prohibit.md) | `no` | Whether this structure cannot be placed near a structure of Adjacent.Disallowed at all. | Phobos |
| [`Adjacent.Disallowed.ProhibitDistance`](../manual/content/keys/adjacent.disallowed.prohibitdistance.md) | 0, the value of `Adjacent` | The cells that must lie between this structure and one of Adjacent.Disallowed. | Phobos |
| [`AIBaseNormal`](../manual/content/keys/aibasenormal.md) | Depends; see the page | Whether the structure extends the base space in which its owner's computer-controlled buildings are placed. | Ares |
| [`AIBuildCounts`](../manual/content/keys/aibuildcounts.md) | `1,1,1`, one copy | How many copies of the BuildingType a computer house plans, per difficulty slot. | Ares |
| [`AIExtraCounts`](../manual/content/keys/aiextracounts.md) | `0,0,0`, no extra copies | The most extra copies of the BuildingType a computer house may add to its plan at random, per difficulty slot. | Ares |
| [`AIInnerBase`](../manual/content/keys/aiinnerbase--buildingtype.md) | the value of CloakGenerator | Makes the computer place the structure near the center of its base. | Ares |
| [`AircraftDockingDir`](../manual/content/keys/aircraftdockingdir.md) | the direction of the structure | The direction in which an aircraft stands on this structure, from 0 to 255. | Phobos |
| [`BarracksExitCell`](../manual/content/keys/barracksexitcell.md) | the exit of its kind of barracks | The cell at which soldiers leave this barracks, counted from its own cell. | Phobos |
| [`BarrelAnimZAdjust`](../manual/content/keys/barrelanimzadjust--buildingtype.md) | `-21` | Sets the depth bias, in pixels, of a building's voxel barrel. | OpenYR |
| [`BuildingRadioLink.SyncOwner`](../manual/content/keys/buildingradiolink.syncowner--buildingtype.md) | the value of `BuildingRadioLink.SyncOwner` in `[General]` | Whether units docked with this structure change their owner together with it. | Phobos |
| [`BuildingRepairedSound`](../manual/content/keys/buildingrepairedsound--buildingtype.md) | the value of `BuildingRepairedSound` in `[AudioVisual]` | The sound of an engineer repairing this structure. | Phobos |
| [`BuildupTime`](../manual/content/keys/builduptime--buildingtype.md) | The [General] BuildupTime | How long a structure of this type plays its construction animation, in game minutes. | Ares |
| [`BunkerDamageMultiplier`](../manual/content/keys/bunkerdamagemultiplier--buildingtype.md) | the value of `BunkerDamageMultiplier` in `[CombatDamage]` | The factor for the damage of a vehicle in this tank bunker. | Phobos |
| [`BunkerROFMultMultiplier`](../manual/content/keys/bunkerrofmultmultiplier.md) | the value of `BunkerROFMultiplier` in `[CombatDamage]` | The factor for the firing rate of a vehicle in this tank bunker. | Phobos |
| [`BunkerStateUpdateDelay`](../manual/content/keys/bunkerstateupdatedelay--buildingtype.md) | the value of `BunkerStateUpdateDelay` in `[General]` | The frames between the steps in which this tank bunker takes in a vehicle or lets it out. | Phobos |
| [`BunkerWallsDownSound`](../manual/content/keys/bunkerwallsdownsound--buildingtype.md) | the value of `BunkerWallsDownSound` in `[AudioVisual]` | The sound of this tank bunker as its walls sink. | Phobos |
| [`BunkerWallsUpSound`](../manual/content/keys/bunkerwallsupsound--buildingtype.md) | the value of `BunkerWallsUpSound` in `[AudioVisual]` | The sound of this tank bunker as its walls rise around a vehicle. | Phobos |
| [`CanC4.AllowZeroDamage`](../manual/content/keys/canc4.allowzerodamage--buildingtype.md) | `no` | A structure with CanC4=no may take no damage at all from a hit that Verses lowers to nothing. | Phobos |
| [`Chronoshift.IsVehicle`](../manual/content/keys/chronoshift.isvehicle--buildingtype.md) | `no` | Marks a structure as a deployed vehicle for the chronosphere. | Ares |
| [`Cloakable.Powered`](../manual/content/keys/cloakable.powered.md) | `no` | With yes, a structure of this type cloaks itself only while it has power. | Ares |
| [`Cloning.Powered`](../manual/content/keys/cloning.powered.md) | they work without power | Whether these cloning vats need power to release a copy. | Phobos |
| [`CloningFacility`](../manual/content/keys/cloningfacility.md) | `no` | Makes the structure release a copy of every vehicle its owner's factories produce. | Ares |
| [`ConsideredVehicle`](../manual/content/keys/consideredvehicle.md) | yes for a structure of one cell with `UndeploysInto`, no for any other | Whether this structure is treated as a vehicle. | Phobos |
| [`Cursor.Spy`](../manual/content/keys/cursor.spy.md) | `Enter` | The cursor shown over a structure of this type when a spy could infiltrate it. | Ares |
| [`Degrade.Amount`](../manual/content/keys/degrade.amount.md) | `[General]` `Degrade.AmountNormal` for `Power` of 0 or more, else `Degrade.AmountConsumer` | Hitpoints this structure loses at each low-power wear step. | Ares |
| [`Degrade.Percentage`](../manual/content/keys/degrade.percentage--buildingtype.md) | `[General]` `Degrade.Percentage` | The share of full strength down to which structures wear in low power. | Ares |
| [`DeployFireDelay`](../manual/content/keys/deployfiredelay.md) | 14 to 16, drawn at random | The frames between two tries of this structure to fire its `DeployFireWeapon`. | Phobos |
| [`DisableDamageSound`](../manual/content/keys/disabledamagesound.md) | `no` | Whether this structure makes no sound as it takes heavy damage. | Phobos |
| [`DisplayIncome.Delay`](../manual/content/keys/displayincome.delay--buildingtype.md) | the [AudioVisual] value | The frames over which this structure's income is added up into one text. | Phobos |
| [`EligibileForAllyBuilding`](../manual/content/keys/eligibileforallybuilding.md) | `no` | Whether an ally's placements may anchor on a building of this type. | OpenTS |
| [`EngineerRepairable`](../manual/content/keys/engineerrepairable--buildingtype.md) | The value of Repairable | With no, an engineer cannot restore this structure to full strength. | Ares |
| [`ExcludeFromMultipleFactoryBonus`](../manual/content/keys/excludefrommultiplefactorybonus.md) | `no` | Whether this factory is left out of the production bonus for several factories. | Phobos |
| [`FactoryOwners.Permanent`](../manual/content/keys/factoryowners.permanent.md) | `no` | Lets a house that captures this structure keep its first owner's plans for good. | Ares |
| [`FactoryPlant.AllowTypes`](../manual/content/keys/factoryplant.allowtypes.md) | every type | Lists the only types this structure makes cheaper. | Phobos |
| [`FactoryPlant.DisallowTypes`](../manual/content/keys/factoryplant.disallowtypes.md) | no type is left out | Lists the types this structure does not make cheaper. | Phobos |
| [`FactoryPlant.MaxCount`](../manual/content/keys/factoryplant.maxcount.md) | -1, no limit | How many structures of this type count for the lower prices of their owner. | Phobos |
| [`Firestorm.Wall`](../manual/content/keys/firestorm.wall--buildingtype.md) | the value of FirestormWall | Another name for FirestormWall, except in the sale of a structure. | Ares |
| [`GateDownSound`](../manual/content/keys/gatedownsound--buildingtype.md) | the GateDown sound of the AudioVisual section | The sound a gate plays as it opens. | Ares |
| [`GateUpSound`](../manual/content/keys/gateupsound--buildingtype.md) | the GateUp sound of the AudioVisual section | The sound a gate plays as it closes. | Ares |
| [`Grinding.AllowAllies`](../manual/content/keys/grinding.allowallies.md) | an ally's unit can be sent in, but the pointer does not offer it | Whether this grinder takes the units of its owner's allies. | Phobos |
| [`Grinding.AllowOwner`](../manual/content/keys/grinding.allowowner.md) | `yes` | Whether this grinder takes the units of its owner. | Phobos |
| [`Grinding.AllowTypes`](../manual/content/keys/grinding.allowtypes.md) | every type | Lists the only units this grinder takes. | Phobos |
| [`Grinding.DisallowTypes`](../manual/content/keys/grinding.disallowtypes.md) | no type is refused | Lists the units this grinder refuses. | Phobos |
| [`Grinding.PlayDieSound`](../manual/content/keys/grinding.playdiesound.md) | `yes` | Whether a unit plays its `DieSound` as this grinder destroys it. | Phobos |
| [`Grinding.Sound`](../manual/content/keys/grinding.sound.md) | the unit's `EnterGrinderSound` | The sound of a unit going into this grinder. | Phobos |
| [`Grinding.Weapon`](../manual/content/keys/grinding.weapon.md) | no weapon | The weapon this grinder fires at itself when it destroys a unit. | Phobos |
| [`Grinding.Weapon.RequiredCredits`](../manual/content/keys/grinding.weapon.requiredcredits.md) | 0, so every unit fires it | The credits this grinder must earn before it fires Grinding.Weapon. | Phobos |
| [`GuardRetryDelay`](../manual/content/keys/guardretrydelay.md) | the value of `BuildingGuardRetryDelay` in `[General]` | The frames between two looks of this armed structure for a target. | Phobos |
| [`Harvester.ScanCorrection`](../manual/content/keys/harvester.scancorrection.md) | `[General]` `SlaveMinerScanCorrection` | How many cells nearer a new spot must be before this slave miner structure moves. | Ares |
| [`IsDestroyableObstacle`](../manual/content/keys/isdestroyableobstacle.md) | `no` | Whether paths of units treat this structure as a wall that they can shoot down. | Phobos |
| [`IsPassable`](../manual/content/keys/ispassable--buildingtype.md) | `no` | With yes, vehicles and soldiers can enter the cells of this structure. | Ares |
| [`LightningRod.Modifier`](../manual/content/keys/lightningrod.modifier--buildingtype.md) | `1.0` | Scales the damage a lightning storm bolt does to a structure with LightningRod=yes. | Ares |
| [`LostEvaEvent`](../manual/content/keys/lostevaevent.md) | `EVA_TechBuildingLost` | The EVA line the player hears on losing a structure of this type that needs an engineer to a capture. | Ares |
| [`MassSelectable`](../manual/content/keys/massselectable--buildingtype.md) | Computed; see the page | Whether a drag selection includes this structure. | Ares |
| [`Message.Capture`](../manual/content/keys/message.capture.md) | `none` | The text shown to the player who captures a structure of this type that needs an engineer. | Ares |
| [`Message.Lost`](../manual/content/keys/message.lost.md) | `none` | The text shown to the player who loses a structure of this type that needs an engineer to a capture. | Ares |
| [`NoAlphaImageOnBuildup`](../manual/content/keys/noalphaimageonbuildup--buildingtype.md) | the value of `NoAlphaImageOnBuildup` in `[AudioVisual]` | Whether this structure shows its `AlphaImage` only once it is built. | Phobos |
| [`NoBuildAreaOnBuildup`](../manual/content/keys/nobuildareaonbuildup.md) | `no` | Whether this structure gives no build area until it is built. | Phobos |
| [`OccupyDamageMultiplier`](../manual/content/keys/occupydamagemultiplier--buildingtype.md) | the value of `OccupyDamageMultiplier` in `[CombatDamage]` | The factor for the damage of soldiers firing from this structure. | Phobos |
| [`OccupyROFMultiplier`](../manual/content/keys/occupyrofmultiplier--buildingtype.md) | the value of `OccupyROFMultiplier` in `[CombatDamage]` | The factor for the firing rate of soldiers firing from this structure. | Phobos |
| [`Overpower.ChargeWeapon`](../manual/content/keys/overpower.chargeweapon.md) | `1` | The charge at which this structure fires its second weapon. | Phobos |
| [`Overpower.KeepOnline`](../manual/content/keys/overpower.keeponline.md) | `2` | The charge that keeps this structure working without power. | Phobos |
| [`PowerPlant.DamageFactor`](../manual/content/keys/powerplant.damagefactor.md) | 1.0, all of it | How much of this power plant's output depends on its health, from 0 to 1. | Phobos |
| [`PowerPlantEnhancer.Amount`](../manual/content/keys/powerplantenhancer.amount.md) | `0` | The power this structure adds to each plant of PowerPlantEnhancer.PowerPlants. | Phobos |
| [`PowerPlantEnhancer.Factor`](../manual/content/keys/powerplantenhancer.factor.md) | `1.0` | The factor this structure applies to the output of each plant of PowerPlantEnhancer.PowerPlants. | Phobos |
| [`PowerPlantEnhancer.MaxCount`](../manual/content/keys/powerplantenhancer.maxcount.md) | -1, no limit | How many structures of this type can enhance one power plant. | Phobos |
| [`PowerPlantEnhancer.PowerPlants`](../manual/content/keys/powerplantenhancer.powerplants.md) | no power plant | Lists the power plants that make more power because of this structure. | Phobos |
| [`PowerPlantEnhancer.Range`](../manual/content/keys/powerplantenhancer.range.md) | 0, any distance | The distance in cells within which this structure enhances power plants. | Phobos |
| [`PowersUp.Buildings`](../manual/content/keys/powersup.buildings.md) | only the one of `PowersUpBuilding` | Lists the structures on which this upgrade can be placed. | Phobos |
| [`PowersUp.Owner`](../manual/content/keys/powersup.owner.md) | `owner` | Whose structures this upgrade can be placed on. | Phobos |
| [`PrismForwarding`](../manual/content/keys/prismforwarding.md) | yes for the [General] PrismType structure, no for every other one | What this structure does in a prism network under Ares rules: yes, no, forward or attack. | Ares |
| [`PrismForwarding.BreakSupport`](../manual/content/keys/prismforwarding.breaksupport.md) | `no` | With yes, this prism tower fires at a target of its own in place of its support beam when it can, under Ares rules. | Ares |
| [`PrismForwarding.ChargeDelay`](../manual/content/keys/prismforwarding.chargedelay.md) | `1` | The frames each link of a prism network waits before it charges, so the farthest towers start first, under Ares rules. | Ares |
| [`PrismForwarding.DamageAdd`](../manual/content/keys/prismforwarding.damageadd.md) | `0` | The damage this prism tower adds to the firing tower's shot before the multiplier, under Ares rules. | Ares |
| [`PrismForwarding.EliteSupportWeapon`](../manual/content/keys/prismforwarding.elitesupportweapon.md) | PrismForwarding.SupportWeapon | The support weapon of this prism tower while it is elite, under Ares rules. | Ares |
| [`PrismForwarding.Intensity`](../manual/content/keys/prismforwarding.intensity.md) | `-2` | How much thicker the beams of this firing prism tower's network get, under Ares rules. | Ares |
| [`PrismForwarding.MaxChainLength`](../manual/content/keys/prismforwarding.maxchainlength.md) | `1` | How many links from the firing tower this prism tower may be and still take feeders, under Ares rules. | Ares |
| [`PrismForwarding.MaxFeeds`](../manual/content/keys/prismforwarding.maxfeeds.md) | [General] PrismSupportMax | The most towers that feed this prism tower directly under Ares rules. | Ares |
| [`PrismForwarding.MaxNetworkSize`](../manual/content/keys/prismforwarding.maxnetworksize.md) | [General] PrismSupportMax | The most towers a network may hold besides this firing prism tower, under Ares rules. | Ares |
| [`PrismForwarding.SupportModifier`](../manual/content/keys/prismforwarding.supportmodifier.md) | [General] PrismSupportModifier | The share of the shot's damage this prism tower adds when it supports, under Ares rules. | Ares |
| [`PrismForwarding.SupportWeapon`](../manual/content/keys/prismforwarding.supportweapon.md) | `none` | The weapon whose range, rest time, sound and beam this prism tower's support beam uses, under Ares rules. | Ares |
| [`PrismForwarding.Targets`](../manual/content/keys/prismforwarding.targets.md) | Its own type only | The structure types this prism tower may support under Ares rules. | Ares |
| [`PrismForwarding.ToAllies`](../manual/content/keys/prismforwarding.toallies.md) | `no` | With yes, this prism tower also supports allied towers, under Ares rules. | Ares |
| [`ProduceCashBudget`](../manual/content/keys/producecashbudget.md) | `0` | The total one structure produces, counted without regard to sign, before it stops. | OpenTS |
| [`ProduceCashDisplay`](../manual/content/keys/producecashdisplay--buildingtype.md) | no, so a payment is not shown | Shows the cash this structure pays as floating text over it. | Ares |
| [`ProduceCashResetOnCapture`](../manual/content/keys/producecashresetoncapture.md) | `no` | Hands each new owner of a cash-producing structure a fresh budget, reviving one that had already spent it. | OpenTS |
| [`ProduceCashStartupOneTime`](../manual/content/keys/producecashstartuponetime.md) | `no` | Limits a structure's capture bonus to the first time it is paid, however often the structure changes hands afterward. | OpenTS |
| [`Refinery.UseStorage`](../manual/content/keys/refinery.usestorage.md) | `no` | With yes, ore unloaded at this refinery goes into its owner's storage buildings instead of the bank. | Ares |
| [`RevealToAll.Radius`](../manual/content/keys/revealtoall.radius.md) | its `Sight` | The cells around this structure that `RevealToAll` reveals to every player. | Phobos |
| [`ReverseEngineersVictims`](../manual/content/keys/reverseengineersvictims.md) | `no` | Makes this grinding structure teach its owner to build the types it grinds up. | Ares |
| [`Rubble.Destroyed`](../manual/content/keys/rubble.destroyed--buildingtype.md) | `none` | The structure type that takes this structure's place when it is destroyed. | Ares |
| [`Rubble.Destroyed.Anim`](../manual/content/keys/rubble.destroyed.anim--buildingtype.md) | `none` | An animation played where a structure of this type stood when Rubble.Destroyed replaces or removes it. | Ares |
| [`Rubble.Destroyed.Owner`](../manual/content/keys/rubble.destroyed.owner--buildingtype.md) | `default` | The house that owns the structure Rubble.Destroyed puts in this structure's place. | Ares |
| [`Rubble.Destroyed.Remove`](../manual/content/keys/rubble.destroyed.remove--buildingtype.md) | `no` | With yes, a destroyed structure of this type leaves nothing in its place, whatever Rubble.Destroyed names. | Ares |
| [`Rubble.Destroyed.Strength`](../manual/content/keys/rubble.destroyed.strength--buildingtype.md) | 0, full strength | The strength the structure Rubble.Destroyed puts in this structure's place starts with. | Ares |
| [`SecretLab.GenerateOnCapture`](../manual/content/keys/secretlab.generateoncapture.md) | `no` | With yes, this tech secret lab draws a new item each time a playing country takes it, under Ares rules. | Ares |
| [`SecretLab.PossibleBoons`](../manual/content/keys/secretlab.possibleboons.md) | [General] SecretInfantry, SecretUnits and SecretBuildings | The items this tech secret lab may draw under Ares rules, in place of the [General] secret lists. | Ares |
| [`SellBuildupLength`](../manual/content/keys/sellbuilduplength.md) | `23` | How many frames of its buildup this structure plays in reverse when it is sold. | Phobos |
| [`SellTime`](../manual/content/keys/selltime.md) | The construction animation's timing from BuildupTime | How long a structure of this type takes to play its sell animation, in game minutes. | Ares |
| [`SolidHeight`](../manual/content/keys/solidheight.md) | 0, so the building is not solid | How many cells of a building's height stop a SubjectToBuildings projectile. | Ares |
| [`SortCameoAsBaseDefense`](../manual/content/keys/sortcameoasbasedefense.md) | Follows `IsBaseDefense=` | Sorts a BuildingType's cameo into the base-defense group of the structures strip. | OpenTS |
| [`Spotlight.Distance`](../manual/content/keys/spotlight.distance--buildingtype.md) | SpotlightLocationRadius from the General section | How far in front of a structure its spotlight lights the ground. | Ares |
| [`Spotlight.StartHeight`](../manual/content/keys/spotlight.startheight--buildingtype.md) | 430 leptons | How high above the ground a structure's spotlight beam starts. | Ares |
| [`SpyEffect.AircraftVeterancy`](../manual/content/keys/spyeffect.aircraftveterancy.md) | `no` | With yes, infiltrating this structure makes the infiltrator's new trainable aircraft veterans. | Ares |
| [`SpyEffect.BuildingVeterancy`](../manual/content/keys/spyeffect.buildingveterancy.md) | `no` | With yes, infiltrating this structure makes the infiltrator's new trainable structures veterans. | Ares |
| [`SpyEffect.Custom`](../manual/content/keys/spyeffect.custom.md) | `no` | With yes, a spy that infiltrates this structure does what the other SpyEffect keys say, instead of the stock effect. | Ares |
| [`SpyEffect.InfantryVeterancy`](../manual/content/keys/spyeffect.infantryveterancy.md) | `no` | With yes, infiltrating this structure makes the infiltrator's new trainable soldiers veterans. | Ares |
| [`SpyEffect.InfiltratorSuperWeapon`](../manual/content/keys/spyeffect.infiltratorsuperweapon.md) | no weapon fires | The superweapon that the spy's house fires at this structure when the spy enters it. | Phobos |
| [`SpyEffect.KeepRadar`](../manual/content/keys/spyeffect.keepradar.md) | `no` | With yes, the reveal from SpyEffect.RevealRadar outlasts the loss of the spied structure. | Ares |
| [`SpyEffect.NavalVeterancy`](../manual/content/keys/spyeffect.navalveterancy.md) | `no` | With yes, infiltrating this structure makes the infiltrator's new trainable ships veterans. | Ares |
| [`SpyEffect.PowerOutageDuration`](../manual/content/keys/spyeffect.poweroutageduration.md) | `0` | How many frames infiltrating this structure cuts the owner's power. | Ares |
| [`SpyEffect.ResetRadar`](../manual/content/keys/spyeffect.resetradar.md) | `no` | With yes, infiltrating this structure shrouds the owner's map again. | Ares |
| [`SpyEffect.ResetSuperweapons`](../manual/content/keys/spyeffect.resetsuperweapons.md) | `no` | With yes, infiltrating this structure restarts the charge of its owner's super weapons. | Ares |
| [`SpyEffect.RevealProduction`](../manual/content/keys/spyeffect.revealproduction--buildingtype.md) | `no` | Lets the house that spied on a SpyEffect.Custom structure see its production, power and money. | Ares |
| [`SpyEffect.RevealRadar`](../manual/content/keys/spyeffect.revealradar.md) | `no` | With yes, a spy entering this radar structure makes the owner's units reveal the map to the spy's side. | Ares |
| [`SpyEffect.SabotageDelay`](../manual/content/keys/spyeffect.sabotagedelay.md) | 0, no sabotage | Frames after a spy gets in before this structure blows up, as if C4 were planted. | Ares |
| [`SpyEffect.StolenMoneyAmount`](../manual/content/keys/spyeffect.stolenmoneyamount.md) | `0` | The number of credits a spy steals from this structure. | Ares |
| [`SpyEffect.StolenMoneyPercentage`](../manual/content/keys/spyeffect.stolenmoneypercentage.md) | `0` | The share of the owner's credits a spy steals from this structure. | Ares |
| [`SpyEffect.StolenTechIndex`](../manual/content/keys/spyeffect.stolentechindex.md) | `none` | The kinds of technology infiltrating this structure steals, as a list of numbers from 0 to 31. | Ares |
| [`SpyEffect.SuperWeapon`](../manual/content/keys/spyeffect.superweapon.md) | `none` | The super weapon a spy's house gains when the spy gets into this structure. | Ares |
| [`SpyEffect.SuperWeaponPermanent`](../manual/content/keys/spyeffect.superweaponpermanent.md) | `no` | Makes the super weapon a spy wins from this structure a lasting one. | Ares |
| [`SpyEffect.UndoReverseEngineer`](../manual/content/keys/spyeffect.undoreverseengineer.md) | `no` | With yes, infiltrating this structure takes away what its owner has reverse engineered. | Ares |
| [`SpyEffect.UnitVeterancy`](../manual/content/keys/spyeffect.unitveterancy.md) | `no` | The same key as SpyEffect.VehicleVeterancy under its other spelling. | Ares |
| [`SpyEffect.VehicleVeterancy`](../manual/content/keys/spyeffect.vehicleveterancy.md) | `no` | With yes, infiltrating this structure makes the infiltrator's new trainable land vehicles veterans. | Ares |
| [`SpyEffect.VictimSuperWeapon`](../manual/content/keys/spyeffect.victimsuperweapon.md) | no weapon fires | The superweapon that its owner fires at this structure when a spy enters it. | Phobos |
| [`StartFacing`](../manual/content/keys/startfacing--buildingtype.md) | the value of `BuildingStartFacing` in `[General]`, then `StartFacing` in its art section | The direction of this structure's turret when it is placed, from 0 to 255. | Phobos |
| [`StartFacing.Random`](../manual/content/keys/startfacing.random.md) | the value of `BuildingStartFacing.Random` in `[General]` | Whether this structure's turret has a random direction when it is placed. | Phobos |
| [`SuperWeapons`](../manual/content/keys/superweapons--buildingtype.md) | `none` | The superweapons a structure grants, or the house intelligence level at which a computer house fires them. | Ares |
| [`Tunnel`](../manual/content/keys/tunnel.md) | `none` | The tunnel network this structure is an entrance to. | Ares |
| [`TurretAnim.FiringFrames`](../manual/content/keys/turretanim.firingframes.md) | 0, the turret shows no firing frames | The frames this structure's turret animation plays for each facing as it fires. | Phobos |
| [`TurretAnim.FiringRate`](../manual/content/keys/turretanim.firingrate.md) | `1` | The game frames that each firing frame of this structure's turret animation lasts. | Phobos |
| [`TurretAnim.IdleFrames`](../manual/content/keys/turretanim.idleframes.md) | `1` | The frames this structure's turret animation has for each of its 32 facings while idle. | Phobos |
| [`TurretAnim.IdleRate`](../manual/content/keys/turretanim.idlerate.md) | `1` | The game frames that each idle frame of this structure's turret animation lasts. | Phobos |
| [`TurretAnim.LowPowerFiringFrames`](../manual/content/keys/turretanim.lowpowerfiringframes.md) | 0, the turret shows no firing frames without power | The frames this structure's turret animation plays for each facing as it fires without power. | Phobos |
| [`TurretAnim.LowPowerIdleFrames`](../manual/content/keys/turretanim.lowpoweridleframes.md) | 0, the idle frames are used | The frames this structure's turret animation has for each facing while idle without power. | Phobos |
| [`UC.DamageMultiplier`](../manual/content/keys/uc.damagemultiplier.md) | `100%` | Multiplies the damage of a passed-through shot that is not fatal, before the occupant's own damage rules. | Ares |
| [`UC.FatalRate`](../manual/content/keys/uc.fatalrate.md) | `0%` | The share of passed-through shots that kill one occupant of the structure outright. | Ares |
| [`UC.PassThrough`](../manual/content/keys/uc.passthrough.md) | `0%` | The share of shots at an occupied structure that hit one of its occupants instead of the structure. | Ares |
| [`UndeploysInto.Sellable`](../manual/content/keys/undeploysinto.sellable--buildingtype.md) | `no` | A structure with UndeploysInto is sold for its price instead of packing up. | Phobos |
| [`Units.RepairPercent`](../manual/content/keys/units.repairpercent.md) | the value of `RepairPercent` | The price of a full repair by this structure, as a part of the unit's cost. | Phobos |
| [`Units.RepairRate`](../manual/content/keys/units.repairrate.md) | `URepairRate`, `IRepairRate` or `ReloadRate` | The minutes between two repair steps of this service depot, hospital or reloading pad. | Phobos |
| [`Units.RepairStep`](../manual/content/keys/units.repairstep.md) | `RepairStep` for vehicles and aircraft, `IRepairStep` for soldiers | The health this structure gives back with each repair step. | Phobos |
| [`Units.UseRepairCost`](../manual/content/keys/units.userepaircost.md) | yes for vehicles, no for soldiers and for aircraft on a reloading pad | Whether repairs by this structure cost credits. | Phobos |
| [`UnitSell`](../manual/content/keys/unitsell--buildingtype.md) | The value of UnitRepair | Whether a vehicle or aircraft at this structure can be sold there. | Ares |

### BulletType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AAOnly`](../manual/content/keys/aaonly--bullettype.md) | `no` | Lets an anti-air projectile aim at objects in the air and at nothing else, forced fire included. | Phobos |
| [`Airburst.RandomClusters`](../manual/content/keys/airburst.randomclusters.md) | `no` | With yes, Airburst.UseCluster picks the cells at random. | Phobos |
| [`Airburst.TargetAsSource`](../manual/content/keys/airburst.targetassource.md) | `no` | With yes, the bomblets of an Airburst projectile start at their own targets. | Phobos |
| [`Airburst.TargetAsSource.SkipHeight`](../manual/content/keys/airburst.targetassource.skipheight--bullettype.md) | [CombatDamage] Airburst.TargetAsSource.SkipHeight, which is no by default | With yes, Airburst.TargetAsSource bomblets start at the projectile's height above their targets. | Phobos |
| [`Airburst.UseCluster`](../manual/content/keys/airburst.usecluster--bullettype.md) | [CombatDamage] Airburst.UseCluster, which is no by default | With yes, an Airburst projectile fires its AirburstWeapon at only Cluster of the cells it covers. | Phobos |
| [`AirburstSpread`](../manual/content/keys/airburstspread.md) | `1.5` for the stock launch, which fills the three-by-three block | Sets which cells an Airburst projectile fires its AirburstWeapon at: every cell within this many cells of the burst. | Ares, Phobos |
| [`AirburstWeapon.ApplyFirepowerMult`](../manual/content/keys/airburstweapon.applyfirepowermult--bullettype.md) | [CombatDamage] AirburstWeapon.ApplyFirepowerMult, which is no by default | With yes, the bomblets carry the AirburstWeapon's Damage times the firer's firepower. | Phobos |
| [`AirburstWeapon.SourceScatterMax`](../manual/content/keys/airburstweapon.sourcescattermax.md) | `0` | The largest distance, in cells, a bomblet's start is moved in a random direction. | Phobos |
| [`AirburstWeapon.SourceScatterMin`](../manual/content/keys/airburstweapon.sourcescattermin.md) | `0` | The smallest distance, in cells, a bomblet's start is moved in a random direction. | Phobos |
| [`AnimLength`](../manual/content/keys/animlength.md) | `1` | The frames of animation each facing of a rotating projectile has. | Ares |
| [`Arcing.AllowElevationInaccuracy`](../manual/content/keys/arcing.allowelevationinaccuracy--bullettype.md) | The value of this key for all types applies | With no, an arcing shot at higher or lower ground lands on its target. | Phobos |
| [`AroundTarget`](../manual/content/keys/aroundtarget.md) | Depends; see the page | Whether the bomblets of a splitting or spreading projectile are placed around its target or around the point it burst at. | Ares, Phobos |
| [`AttachedSystem`](../manual/content/keys/attachedsystem--bullettype.md) | `none` | A smoke particle system that follows each projectile of this type in flight. | Ares |
| [`AU`](../manual/content/keys/au--bullettype.md) | `no` | Lets the projectile hit technos that are underground (the warhead also needs AffectsUnderground). | Phobos |
| [`BallisticScatter.Max`](../manual/content/keys/ballisticscatter.max.md) | the `[CombatDamage]` `BallisticScatter` value | The most a projectile type moves the aim point of an inaccurate arcing shot, in cells. | Ares, Phobos |
| [`BallisticScatter.Min`](../manual/content/keys/ballisticscatter.min.md) | Depends; see the page | The least a projectile type moves the aim point of an inaccurate arcing shot, in cells. | Ares, Phobos |
| [`ClusterScatter.Max`](../manual/content/keys/clusterscatter.max.md) | `2.0` | The farthest distance, in cells, that the later blasts of a Cluster projectile land from the first. | Phobos |
| [`ClusterScatter.Min`](../manual/content/keys/clusterscatter.min.md) | `1.0` | The nearest distance, in cells, that the later blasts of a Cluster projectile land from the first. | Phobos |
| [`Interceptable`](../manual/content/keys/interceptable--bullettype.md) | [CombatDamage] ProjectileInterceptable, which is no by default | With yes, interceptors can shoot at this projectile. | Phobos |
| [`Interceptable.DeleteOnIntercept`](../manual/content/keys/interceptable.deleteonintercept--bullettype.md) | `no` | With yes, the projectile vanishes without bursting when it is shot down. | Phobos |
| [`Interceptable.WeaponOverride`](../manual/content/keys/interceptable.weaponoverride--bullettype.md) | `none` | A weapon whose damage and warhead the projectile takes on when an interceptor hits it. | Phobos |
| [`MissileSafetyAltitude`](../manual/content/keys/missilesafetyaltitude--bullettype.md) | The value of this key for all types applies | Per-projectile safety altitude for missiles. | Phobos |
| [`Parachuted.MaxFallRate`](../manual/content/keys/parachuted.maxfallrate--bullettype.md) | The [General] key ParachuteMaxFallRate applies | Caps the descent speed of a parachuted projectile. | Phobos |
| [`RetargetSelf`](../manual/content/keys/retargetself.md) | `yes` | Whether a bomblet from a splitting projectile can pick the carrier's firer as its target. | Phobos |
| [`RetargetSelf.Probability`](../manual/content/keys/retargetself.probability.md) | `0.5` | The chance that a bomblet which draws the carrier's firer keeps it as its target. | Phobos |
| [`Shrapnel.AffectsBuildings`](../manual/content/keys/shrapnel.affectsbuildings--bullettype.md) | the [CombatDamage] value | With yes, this projectile throws its shrapnel when it hits a structure. | Phobos |
| [`Shrapnel.AffectsGround`](../manual/content/keys/shrapnel.affectsground--bullettype.md) | the [CombatDamage] value | With yes, this projectile throws its shrapnel when it hits a cell with no object on it. | Phobos |
| [`Shrapnel.ObeyWarheadTriggerConditions`](../manual/content/keys/shrapnel.obeywarheadtriggerconditions--bullettype.md) | The value of this key for all types applies | Applies warhead trigger conditions and invoker-only checks to shrapnel hits. | Phobos |
| [`Splits.AllowRepeatTargets`](../manual/content/keys/splits.allowrepeattargets--bullettype.md) | [CombatDamage] Splits.AllowRepeatTargets, which is no by default | With yes, a split's bomblets cycle through the candidates, so an object can be the target of several. | Phobos |
| [`Splits.TargetCellRange`](../manual/content/keys/splits.targetcellrange.md) | `3` | How many cells from the search point a split's random cell targets can be; below 0, no cells. | Phobos |
| [`Splits.TargetingDistance`](../manual/content/keys/splits.targetingdistance.md) | `5` | How far, in cells, an object can be from the point a split searches around and still be a bomblet's target. | Phobos |
| [`Splits.TargetingDistance.Cylindrical`](../manual/content/keys/splits.targetingdistance.cylindrical--bullettype.md) | [CombatDamage] Splits.TargetingDistance.Cylindrical, which is no by default | With yes, a split's candidate search ignores how high an object is. | Phobos |
| [`Splits.UseWeaponTargeting`](../manual/content/keys/splits.useweapontargeting--bullettype.md) | [CombatDamage] Splits.UseWeaponTargeting, which is no by default | With yes, only objects the AirburstWeapon could target are candidates for a split's bomblets. | Phobos |
| [`SubjectToBuildings`](../manual/content/keys/subjecttobuildings.md) | `no` | Makes a projectile explode on a building that is solid to it, so that it cannot fly through. | Ares |
| [`SubjectToGround`](../manual/content/keys/subjecttoground.md) | `no` | Makes a weapon with this projectile treat a target as blocked when the line to it passes below the ground. | Phobos |
| [`SubjectToLand`](../manual/content/keys/subjecttoland--bullettype.md) | `no` | Treats land as an obstacle. | Phobos |
| [`SubjectToTrenches`](../manual/content/keys/subjecttotrenches.md) | `yes` | With no, every shot of this projectile at a structure with UC.PassThrough passes through to its occupants. | Ares |
| [`SubjectToWater`](../manual/content/keys/subjecttowater--bullettype.md) | `no` | Treats water as an obstacle. | Phobos |
| [`Vertical.AircraftFix`](../manual/content/keys/vertical.aircraftfix--bullettype.md) | The value of this key for all types applies | A Vertical projectile of an aircraft drops straight down instead of taking the speed of the aircraft. | Phobos |
| [`VerticalInitialFacing`](../manual/content/keys/verticalinitialfacing--bullettype.md) | Yes for a voxel, and for a Vertical projectile when the rules are written for Phobos | Forces or disables the downward initial facing of voxel and Vertical projectiles. | Phobos |

### HouseType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AI.PowerPlants`](../manual/content/keys/ai.powerplants.md) | The country's side decides, through its regular and advanced power plants | The structures a computer house of the country builds when it is short of power. | Ares |
| [`AIRandomSelectionWeight`](../manual/content/keys/airandomselectionweight.md) | The country's `RandomSelectionWeight` | This country's share of a computer player's random country pick. | Ares |
| [`AttachEffect.AttachOnOwnerChange`](../manual/content/keys/attacheffect.attachonownerchange.md) | [General] AttachEffects.AttachOnOwnerChange, which is no by default | With yes, an object that a house of this country takes over gets the country's attached effects. | Phobos |
| [`AttachEffect.AttachTypes`](../manual/content/keys/attacheffect.attachtypes--housetype.md) | `none` | Phobos attached effect types every object of a house of this country gets on itself. | Phobos |
| [`AttachEffect.Delays`](../manual/content/keys/attacheffect.delays--housetype.md) | `0` | Frames each of the country's attached effects waits after running out before it starts again. | Phobos |
| [`AttachEffect.DurationOverrides`](../manual/content/keys/attacheffect.durationoverrides--housetype.md) | `none` | Durations that replace the Duration of the country's attached effects, one for each. | Phobos |
| [`AttachEffect.InitialDelays`](../manual/content/keys/attacheffect.initialdelays--housetype.md) | `0` | Frames each of the country's attached effects waits before it first works. | Phobos |
| [`AttachEffect.RecreationDelays`](../manual/content/keys/attacheffect.recreationdelays--housetype.md) | `-1` | Frames after which each of the country's attached effects comes back once it is discarded or removed. | Phobos |
| [`CanBeDriven`](../manual/content/keys/canbedriven--housetype.md) | the value of MultiplayPassive | Whether CanDrive soldiers can take over vehicles that this country owns. | Ares |
| [`Degrades`](../manual/content/keys/degrades--housetype.md) | no for a `MultiplayPassive=yes` country, else yes | Whether a side's structures wear down in low power. | Ares |
| [`File.Flag`](../manual/content/keys/file.flag.md) | Computed; see the page | The PCX file shown as the country's flag beside a player's name on the loading screen. | Ares |
| [`File.LoadScreen`](../manual/content/keys/file.loadscreen.md) | Computed; see the page | The shape drawn as the loading screen of a skirmish or multiplayer match for a player of the country. | Ares |
| [`File.LoadScreenPAL`](../manual/content/keys/file.loadscreenpal.md) | Computed; see the page | The palette the country's loading screen is drawn with. | Ares |
| [`File.ObserverBackground`](../manual/content/keys/file.observerbackground.md) | `none` | The 121 by 96 picture Ares shows behind the country's flag in observer mode. | Ares |
| [`File.ObserverFlag`](../manual/content/keys/file.observerflag.md) | `none` | The flag file Ares shows for the country in observer mode. | Ares |
| [`File.ObserverFlagAltPalette`](../manual/content/keys/file.observerflagaltpalette.md) | `no` | Chooses the palette Ares draws a SHP observer flag with. | Ares |
| [`File.Taunt`](../manual/content/keys/file.taunt.md) | `none` | The sound files the country's taunt commands are meant to play, in Ares's naming. | Ares |
| [`GivesBounty`](../manual/content/keys/givesbounty.md) | `yes` | Whether destroying this country's objects pays bounty to the destroyer's owner. | Ares |
| [`ListIndex`](../manual/content/keys/listindex.md) | `100` | Where the country stands in the lists of countries that the lobbies offer. | Ares |
| [`LoadingTheme`](../manual/content/keys/loadingtheme--housetype.md) | The loading theme of the country's side | The value names a theme from the theme file, such as `FoehnLoad`. | Ares |
| [`LoadScreenText.Brief`](../manual/content/keys/loadscreentext.brief.md) | Computed; see the page | The string table label of the description printed on the country's loading screen. | Ares |
| [`LoadScreenText.Color`](../manual/content/keys/loadscreentext.color.md) | Computed; see the page | The color scheme of the text on the country's loading screen. | Ares |
| [`LoadScreenText.Name`](../manual/content/keys/loadscreentext.name.md) | Computed; see the page | The string table label of the country name printed on its loading screen. | Ares |
| [`LoadScreenText.SpecialName`](../manual/content/keys/loadscreentext.specialname.md) | Computed; see the page | The string table label of the special unit's name printed on the country's loading screen. | Ares |
| [`MenuText.Status`](../manual/content/keys/menutext.status.md) | `none` | The text shown for a country in the lobby's country list. | Ares |
| [`ParaDrop.Aircraft`](../manual/content/keys/paradrop.aircraft--housetype.md) | The country's side aircraft | Names the aircraft that carries paratroopers. | Ares |
| [`ParaDrop.Num`](../manual/content/keys/paradrop.num--housetype.md) | The country's side counts | Gives the count of each paradrop type. | Ares |
| [`ParaDrop.Types`](../manual/content/keys/paradrop.types--housetype.md) | The country's side lists | Lists the types a paradrop drops. | Ares |
| [`RandomSelectionWeight`](../manual/content/keys/randomselectionweight.md) | `1` | This country's share of a random country pick. | Ares |
| [`StartInMultiplayer.WithConst`](../manual/content/keys/startinmultiplayer.withconst.md) | `no` | Starts the country with a finished construction yard in place of its base unit. | Ares |
| [`VeteranBuildings`](../manual/content/keys/veteranbuildings--housetype.md) | (none) | The structure types that a house of this country makes veterans when it creates them. | Ares, Phobos |
| [`VeteranDefenses`](../manual/content/keys/veterandefenses--housetype.md) | `none` | Defensive BuildingTypes (BuildCat=Combat) that this country starts as veteran. | Phobos |

### InfantryType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`CanDrive`](../manual/content/keys/candrive--infantrytype.md) | `no` | Lets a soldier take over a vehicle that belongs to a house that can be driven from. | Ares |
| [`Cloakable.Deployed`](../manual/content/keys/cloakable.deployed.md) | `no` | With yes, a soldier of this type cloaks itself only while deployed. | Ares |
| [`Convert.Script`](../manual/content/keys/convert.script--infantrytype.md) | none, so the soldier keeps its type on the script line | The type a vehicle or soldier of this type becomes when its team runs a Convert type script line. | Ares |
| [`IsCow`](../manual/content/keys/iscow.md) | yes for the type named COW, otherwise no | Gives the soldier the cow's idle behaviour, wandering about often, even under human control. | Ares |
| [`IsDesolator`](../manual/content/keys/isdesolator.md) | yes for the type named DESO, otherwise no | Stops the soldier's AreaFire deploy weapon from aiming at the soldier's own cell. | Ares |
| [`NoSelfGuardArea`](../manual/content/keys/noselfguardarea--infantrytype.md) | `no` | `NoSelfGuardArea` is an Ares key. | Ares |
| [`Promote.EliteType`](../manual/content/keys/promote.elitetype--infantrytype.md) | none, so the soldier keeps its type | The type an infantryman, vehicle or aircraft of this type becomes when it is promoted to elite. | Ares |
| [`Promote.VeteranType`](../manual/content/keys/promote.veterantype--infantrytype.md) | none, so the soldier keeps its type | The type an infantryman, vehicle or aircraft of this type becomes when it is promoted to veteran. | Ares |
| [`VehicleThief.BreakMindControl`](../manual/content/keys/vehiclethief.breakmindcontrol--infantrytype.md) | `yes` | Whether a vehicle thief may take a mind-controlled vehicle, freeing it from its controller. | Ares |
| [`VehicleThief.EnterSound`](../manual/content/keys/vehiclethief.entersound--infantrytype.md) | none, so the capture is silent | The sound a soldier plays where it takes over a vehicle. | Ares |
| [`VehicleThief.KillPilots`](../manual/content/keys/vehiclethief.killpilots--infantrytype.md) | `0` | How many of a vehicle's pilots this vehicle thief kills when it takes the vehicle, so they cannot escape it later. | Ares |
| [`VehicleThief.LeaveSound`](../manual/content/keys/vehiclethief.leavesound--infantrytype.md) | `none` | The sound a soldier plays where it steps out of the wreck of a vehicle it took. | Ares |
| [`VehicleThief.OneTime`](../manual/content/keys/vehiclethief.onetime--infantrytype.md) | `no` | With yes, a vehicle thief is used up by the theft and does not step out when the vehicle dies. | Ares |

### Object types

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AirRate`](../manual/content/keys/airrate--aircrafttype.md) | 0, so the walk and idle rates apply in the air as well | The frames between animation steps while the object is off the ground. | Ares |
| [`AlternateTheaterArt`](../manual/content/keys/alternatetheaterart--aircrafttype.md) | no, so the type always draws its own art section | Makes the type draw the art section that carries its theater's image letter. | Ares |
| [`AmphibiousEnter`](../manual/content/keys/amphibiousenter--aircrafttype.md) | the [General] value | Passengers can board a transport of this type while it stands on water. | Phobos |
| [`AmphibiousUnload`](../manual/content/keys/amphibiousunload--aircrafttype.md) | the [General] value | A vehicle transport of this type picks its unloading cells by the speed type of its first passenger. | Phobos |
| [`ApproachTarget.PursuitTarget`](../manual/content/keys/approachtarget.pursuittarget--aircrafttype.md) | `no` | Makes an object of this type approach its target itself, not a spot at weapon range. | Phobos |
| [`ApproachTarget.StopWhenInRange`](../manual/content/keys/approachtarget.stopwheninrange--aircrafttype.md) | the [General] value | Makes an object of this type stop as soon as its target is in range. | Phobos |
| [`AttachEffect.Animation`](../manual/content/keys/attacheffect.animation--aircrafttype.md) | `none` | The animation shown on an object while an attached effect lasts. | Ares |
| [`AttachEffect.ArmorMultiplier`](../manual/content/keys/attacheffect.armormultiplier--aircrafttype.md) | `1.0` | Divides the damage an object takes while an attached effect lasts. | Ares |
| [`AttachEffect.AttachTypes`](../manual/content/keys/attacheffect.attachtypes--aircrafttype.md) | `none` | Phobos attached effect types every object of this type keeps on itself. | Phobos |
| [`AttachEffect.Cloakable`](../manual/content/keys/attacheffect.cloakable--aircrafttype.md) | `no` | Whether an object can cloak while an attached effect lasts. | Ares |
| [`AttachEffect.Delay`](../manual/content/keys/attacheffect.delay--aircrafttype.md) | `0` | `AttachEffect.Delay` is how many frames after an object's own effect ends, or is removed on entry, it is attached again. | Ares |
| [`AttachEffect.Delays`](../manual/content/keys/attacheffect.delays--aircrafttype.md) | `0` | Frames each of the type's own attached effects waits after running out before it starts again. | Phobos |
| [`AttachEffect.DiscardOnEntry`](../manual/content/keys/attacheffect.discardonentry--aircrafttype.md) | `no` | Whether an attached effect is removed when the object leaves the map. | Ares |
| [`AttachEffect.Duration`](../manual/content/keys/attacheffect.duration--aircrafttype.md) | `0` | How many frames an attached effect lasts; 0 attaches nothing. | Ares |
| [`AttachEffect.DurationOverrides`](../manual/content/keys/attacheffect.durationoverrides--aircrafttype.md) | `none` | Durations that replace the Duration of the type's own attached effects, one for each. | Phobos |
| [`AttachEffect.FirepowerMultiplier`](../manual/content/keys/attacheffect.firepowermultiplier--aircrafttype.md) | `1.0` | Multiplies the damage of the shots an object fires while an attached effect lasts. | Ares |
| [`AttachEffect.ForceDecloak`](../manual/content/keys/attacheffect.forcedecloak--aircrafttype.md) | `no` | Whether attaching an effect uncloaks the object. | Ares |
| [`AttachEffect.InitialDelay`](../manual/content/keys/attacheffect.initialdelay--aircrafttype.md) | `0` | `AttachEffect.InitialDelay` is how many frames after an object of this type enters the game its own effect is attached for the first time. | Ares |
| [`AttachEffect.InitialDelays`](../manual/content/keys/attacheffect.initialdelays--aircrafttype.md) | `0` | Frames each of the type's own attached effects waits before it first works. | Phobos |
| [`AttachEffect.PenetratesIronCurtain`](../manual/content/keys/attacheffect.penetratesironcurtain--aircrafttype.md) | `no` | Whether an effect can be attached to an object under the Iron Curtain or a Force Shield. | Ares |
| [`AttachEffect.RecreationDelays`](../manual/content/keys/attacheffect.recreationdelays--aircrafttype.md) | `-1` | Frames after which each of the type's own attached effects comes back once it is discarded or removed. | Phobos |
| [`AttachEffect.ROFMultiplier`](../manual/content/keys/attacheffect.rofmultiplier--aircrafttype.md) | `1.0` | Multiplies the reload time of an object while an attached effect lasts. | Ares |
| [`AttachEffect.SpeedMultiplier`](../manual/content/keys/attacheffect.speedmultiplier--aircrafttype.md) | `1.0` | Multiplies the movement speed of an object while an attached effect lasts. | Ares |
| [`AttachEffect.TemporalHidesAnim`](../manual/content/keys/attacheffect.temporalhidesanim--aircrafttype.md) | `no` | Whether an attached effect's animation is hidden while a temporal weapon warps the object out. | Ares |
| [`AttackMove.PursuitTarget`](../manual/content/keys/attackmove.pursuittarget--aircrafttype.md) | `no` | Makes an object of this type approach its target itself, not a spot at weapon range. | Phobos |
| [`AttackMove.StopWhenTargetAcquired`](../manual/content/keys/attackmove.stopwhentargetacquired--aircrafttype.md) | the [General] value | Makes an object of this type stop as soon as its target is in range. | Phobos |
| [`AutoDeath.AfterDelay`](../manual/content/keys/autodeath.afterdelay--aircrafttype.md) | 0 (no limit) | Frames after its first check that an object dies. | Phobos |
| [`AutoDeath.AllowLimboed`](../manual/content/keys/autodeath.allowlimboed--aircrafttype.md) | the [CombatDamage] value | Whether this type's AutoDeath conditions are checked while an object is a passenger. | Phobos |
| [`AutoDeath.Behavior`](../manual/content/keys/autodeath.behavior--aircrafttype.md) | none (no AutoDeath) | How an object of this type ends when one of its AutoDeath conditions is met. | Phobos |
| [`AutoDeath.OnAmmoDepletion`](../manual/content/keys/autodeath.onammodepletion--aircrafttype.md) | `no` | With yes, an object dies when its ammunition runs out. | Phobos |
| [`AutoDeath.OnOwnerChange`](../manual/content/keys/autodeath.onownerchange--aircrafttype.md) | `no` | With yes, an object dies after its owner changes. | Phobos |
| [`AutoDeath.OnOwnerChange.ComputerToHuman`](../manual/content/keys/autodeath.onownerchange.computertohuman--aircrafttype.md) | the AutoDeath.OnOwnerChange value | Whether a change from a computer owner to a human-controlled one kills the object. | Phobos |
| [`AutoDeath.OnOwnerChange.HumanToComputer`](../manual/content/keys/autodeath.onownerchange.humantocomputer--aircrafttype.md) | the AutoDeath.OnOwnerChange value | Whether a change from a human-controlled owner to a computer one kills the object. | Phobos |
| [`AutoDeath.PlayerMoney.Max`](../manual/content/keys/autodeath.playermoney.max--aircrafttype.md) | -1 (unused) | The object dies while its owner's money is at or below this. | Phobos |
| [`AutoDeath.PlayerMoney.Min`](../manual/content/keys/autodeath.playermoney.min--aircrafttype.md) | -1 (unused) | The object dies while its owner's money is at or above this. | Phobos |
| [`AutoDeath.PlayerPowerState`](../manual/content/keys/autodeath.playerpowerstate--aircrafttype.md) | `none` | The owner's power state that kills an object of this type. | Phobos |
| [`AutoDeath.TechnosDontExist`](../manual/content/keys/autodeath.technosdontexist--aircrafttype.md) | `none` | Object types whose absence kills an object of this type. | Phobos |
| [`AutoDeath.TechnosDontExist.AllowLimboed`](../manual/content/keys/autodeath.technosdontexist.allowlimboed--aircrafttype.md) | the [CombatDamage] value | Whether objects off the map, such as passengers, count for AutoDeath.TechnosDontExist. | Phobos |
| [`AutoDeath.TechnosDontExist.Any`](../manual/content/keys/autodeath.technosdontexist.any--aircrafttype.md) | `no` | With yes, one missing type of AutoDeath.TechnosDontExist is enough. | Phobos |
| [`AutoDeath.TechnosDontExist.Houses`](../manual/content/keys/autodeath.technosdontexist.houses--aircrafttype.md) | `owner` | Whose objects count for AutoDeath.TechnosDontExist, as seen from the object's owner. | Phobos |
| [`AutoDeath.TechnosExist`](../manual/content/keys/autodeath.technosexist--aircrafttype.md) | `none` | Object types whose presence kills an object of this type. | Phobos |
| [`AutoDeath.TechnosExist.AllowLimboed`](../manual/content/keys/autodeath.technosexist.allowlimboed--aircrafttype.md) | the [CombatDamage] value | Whether objects off the map, such as passengers, count for AutoDeath.TechnosExist. | Phobos |
| [`AutoDeath.TechnosExist.Any`](../manual/content/keys/autodeath.technosexist.any--aircrafttype.md) | `yes` | With no, every type of AutoDeath.TechnosExist must exist. | Phobos |
| [`AutoDeath.TechnosExist.Houses`](../manual/content/keys/autodeath.technosexist.houses--aircrafttype.md) | `owner` | Whose objects count for AutoDeath.TechnosExist, as seen from the object's owner. | Phobos |
| [`AutoDeath.VanishAnimation`](../manual/content/keys/autodeath.vanishanimation--aircrafttype.md) | `none` | The animations, one picked at random, that play where an object vanishes. | Phobos |
| [`Berserk.ROFMultiplier`](../manual/content/keys/berserk.rofmultiplier.md) | [CombatDamage] BerserkROFMultiplier | Multiplies the reload time of a berserk object of this type; smaller fires faster. | Ares |
| [`Bounty`](../manual/content/keys/bounty.md) | `no` | Makes the house that owns this object collect a bounty whenever the object destroys an enemy object. | Ares |
| [`Bounty.Display`](../manual/content/keys/bounty.display.md) | [AudioVisual] BountyDisplay, which is no when it is also absent | Whether the bounty this object earns its owner is shown over the destroyed object. | Ares |
| [`Bounty.EliteValue`](../manual/content/keys/bounty.elitevalue.md) | Bounty.Value from the same section, or 0 when that is also absent | The bounty this object pays when it is destroyed as an elite, overriding Bounty.Value. | Ares |
| [`Bounty.RookieValue`](../manual/content/keys/bounty.rookievalue.md) | Bounty.Value from the same section, or 0 when that is also absent | The bounty this object pays when it is destroyed as a rookie, overriding Bounty.Value. | Ares |
| [`Bounty.Value`](../manual/content/keys/bounty.value.md) | `0` | The bounty this object pays when it is destroyed, set for the rookie, veteran and elite ranks at once. | Ares |
| [`Bounty.VeteranValue`](../manual/content/keys/bounty.veteranvalue.md) | Bounty.Value from the same section, or 0 when that is also absent | The bounty this object pays when it is destroyed as a veteran, overriding Bounty.Value. | Ares |
| [`BuildTime.Cost`](../manual/content/keys/buildtime.cost.md) | The type's Cost | The credits this type's build time is worked out from, in place of its Cost. | Ares |
| [`BuildTime.LowPowerPenalty`](../manual/content/keys/buildtime.lowpowerpenalty.md) | [General] LowPowerPenaltyModifier | The multiplier on the owner's power shortfall for this type, in place of LowPowerPenaltyModifier. | Ares |
| [`BuildTime.MaxLowPower`](../manual/content/keys/buildtime.maxlowpower.md) | [General] MaxLowPowerProductionSpeed | The highest production speed while the owner is short of power for this type, in place of MaxLowPowerProductionSpeed. | Ares |
| [`BuildTime.MinLowPower`](../manual/content/keys/buildtime.minlowpower.md) | [General] MinLowPowerProductionSpeed | The lowest production speed for this type, in place of MinLowPowerProductionSpeed. | Ares |
| [`BuildTime.MultipleFactory`](../manual/content/keys/buildtime.multiplefactory.md) | [General] MultipleFactory | The build-time multiplier each factory past the first applies to production of this type, in place of MultipleFactory. | Ares, Phobos |
| [`BuildTime.Speed`](../manual/content/keys/buildtime.speed.md) | [General] BuildSpeed | The minutes this type takes per 1000 credits of build cost, in place of BuildSpeed. | Ares |
| [`BunkerableAnyway`](../manual/content/keys/bunkerableanyway.md) | `no` | Whether this vehicle can enter a tank bunker that its other keys keep it out of. | Phobos |
| [`CameoPriority`](../manual/content/keys/cameopriority--aircrafttype.md) | `0` | A greater value puts this type's cameo ahead of the others on its strip, before every other ordering rule. | Phobos |
| [`CameoSortOrder`](../manual/content/keys/cameosortorder--aircrafttype.md) | `0` | Orders a type's sidebar cameo among the cameos of the same kind. | OpenTS |
| [`CanBeDriven`](../manual/content/keys/canbedriven--aircrafttype.md) | `yes` | Whether a CanDrive soldier can take over vehicles of this type. | Ares |
| [`CanBeReversed`](../manual/content/keys/canbereversed.md) | `yes` | Whether grinding up an object of this type in a reverse engineering structure teaches its owner anything. | Ares |
| [`CanPassiveAquire.Cloak`](../manual/content/keys/canpassiveaquire.cloak.md) | `yes` | With no, a cloakable object of this type on the Guard mission never picks a target on its own. | Ares |
| [`CanPassiveAquire.Guard`](../manual/content/keys/canpassiveaquire.guard.md) | `yes` | With no, an object of this type on the Guard mission never picks a target on its own. | Ares |
| [`Chronoshift.Allow`](../manual/content/keys/chronoshift.allow.md) | `yes` | Lets the chronosphere skip a vehicle, infantry type or landed aircraft, leaving it where it is. | Ares |
| [`Chronoshift.Crushable`](../manual/content/keys/chronoshift.crushable.md) | `yes` | Stops a unit the chronosphere sets down on this object from destroying it; the arriving unit is destroyed instead. | Ares |
| [`CivilianEnemy`](../manual/content/keys/civilianenemy--aircrafttype.md) | `no` | With yes, other houses' units pick this object as a target although a neutral house owns it. | Ares |
| [`Cloakable.Allowed`](../manual/content/keys/cloakable.allowed.md) | `yes` | With no, objects of this type never cloak. | Ares |
| [`Cloakable.Stages`](../manual/content/keys/cloakable.stages.md) | [General] CloakingStages | How many steps this object type takes to hide and to reappear. | Ares |
| [`CloakSound`](../manual/content/keys/cloaksound--aircrafttype.md) | [AudioVisual] CloakSound | The sound played at an object's position as it starts to hide or to reappear. | Ares |
| [`Cloneable`](../manual/content/keys/cloneable.md) | `yes` | With no, a cloning structure does not copy a soldier of this type. | Ares |
| [`ClonedAs`](../manual/content/keys/clonedas.md) | this type | The type a cloning structure releases when it copies this object. | Ares |
| [`ClonedAt`](../manual/content/keys/clonedat--aircrafttype.md) | `none` | `ClonedAt` is an Ares key that lists the structures that copy this infantryman or vehicle. | Ares |
| [`CombatAlert`](../manual/content/keys/combatalert--aircrafttype.md) | the CombatAlert.Default value, else yes unless the type is Insignificant or Spawned | Turns combat alerts off or on for one object type. | Phobos |
| [`CombatAlert.EVA`](../manual/content/keys/combatalert.eva.md) | `EVA_UnitsInCombat` | The EVA line a combat alert speaks for this type. | Phobos |
| [`CombatAlert.NotBuilding`](../manual/content/keys/combatalert.notbuilding.md) | no, except yes for a structure that undeploys into a vehicle and covers one cell | With yes, a structure of this type can raise combat alerts even when structures are ignored. | Phobos |
| [`CombatAlert.UseAttackVoice`](../manual/content/keys/combatalert.useattackvoice--aircrafttype.md) | the [AudioVisual] value | Whether a combat alert plays this type's first VoiceAttack. | Phobos |
| [`CombatAlert.UseEVA`](../manual/content/keys/combatalert.useeva--aircrafttype.md) | the [AudioVisual] value | Whether a combat alert with no voice to play speaks an EVA line for this type. | Phobos |
| [`CombatAlert.UseFeedbackVoice`](../manual/content/keys/combatalert.usefeedbackvoice--aircrafttype.md) | the [AudioVisual] value | Whether a combat alert plays this type's first VoiceFeedback. | Phobos |
| [`Crashable`](../manual/content/keys/crashable--aircrafttype.md) | `yes` | Whether a destroyed object of this type falls, or what happens to its passengers when it is destroyed. | Ares, Phobos |
| [`Crew.EngineerChance`](../manual/content/keys/crew.engineerchance.md) | 25 for a structure that builds buildings, otherwise 0 | The odds in percent that a survivor of this structure type is an engineer. | Ares |
| [`Crew.TechnicianChance`](../manual/content/keys/crew.technicianchance.md) | An armed object has 15 percent odds, and an unarmed one none | The odds in percent that a survivor of this type is its owner's technician rather than its side's crew. | Ares |
| [`CrushDamage`](../manual/content/keys/crushdamage.md) | `0` | Damage a vehicle takes when it crushes an object of this type, at every rank. | Ares |
| [`CrushDamage.Elite`](../manual/content/keys/crushdamage.elite.md) | The value of CrushDamage | Crush damage for an elite object of this type. | Ares |
| [`CrushDamage.Rookie`](../manual/content/keys/crushdamage.rookie.md) | The value of CrushDamage | Crush damage for a rookie object of this type. | Ares |
| [`CrushDamage.Veteran`](../manual/content/keys/crushdamage.veteran.md) | The value of CrushDamage | Crush damage for a veteran object of this type. | Ares |
| [`CrushDamage.Warhead`](../manual/content/keys/crushdamage.warhead.md) | The rules' C4Warhead | The warhead that deals a crusher's crush damage. | Ares |
| [`Cursor.Deploy`](../manual/content/keys/cursor.deploy.md) | `Deploy` | The cursor shown over a selected object of this type when a click would deploy it. | Ares |
| [`Cursor.Enter`](../manual/content/keys/cursor.enter.md) | `Enter` | The cursor shown over an object of this type when a selected object could enter it. | Ares |
| [`Cursor.Move`](../manual/content/keys/cursor.move.md) | `Move` | The cursor shown when a click would order a selected object of this type to move. | Ares |
| [`Cursor.NoDeploy`](../manual/content/keys/cursor.nodeploy.md) | `NoDeploy` | The cursor shown over a selected object of this type when a deploy click is refused. | Ares |
| [`Cursor.NoEnter`](../manual/content/keys/cursor.noenter.md) | `NoEnter` | The cursor shown over an object of this type when a selected object cannot enter it. | Ares |
| [`Cursor.NoMove`](../manual/content/keys/cursor.nomove.md) | `NoMove` | The cursor shown when a selected object of this type cannot move to the cell under the pointer. | Ares |
| [`DamageSmokeParticleSystems`](../manual/content/keys/damagesmokeparticlesystems.md) | The `DamageParticleSystems` entries with `BehavesLike=Smoke` | The smoke particle systems an object picks from when a hit leaves it at yellow or red health. | Ares |
| [`DamageSparks`](../manual/content/keys/damagesparks.md) | The `Cyborg` value for an infantry type, else no | Lets a damaged object throw sparks from its spark particle systems. | Ares |
| [`DamageSparksParticleSystems`](../manual/content/keys/damagesparksparticlesystems.md) | The `DamageParticleSystems` entries with `BehavesLike=Spark` | The spark particle systems a damaged object picks from. | Ares |
| [`DecloakSound`](../manual/content/keys/decloaksound--aircrafttype.md) | The type's own CloakSound, then [AudioVisual] DecloakSound, then [AudioVisual] CloakSound | The sound played at an object's position as it starts to reappear from cloaking. | Ares |
| [`DigIn`](../manual/content/keys/digin.md) | [AudioVisual] Dig | The animation a tunneling vehicle of this type plays as it digs in, in place of Dig. | Ares |
| [`DigInSound`](../manual/content/keys/diginsound.md) | [AudioVisual] DigSound | The sound a tunneling vehicle of this type plays as it digs in, in place of DigSound. | Ares |
| [`DigOut`](../manual/content/keys/digout.md) | [AudioVisual] Dig | The animation a tunneling vehicle of this type plays as it digs out, in place of Dig. | Ares |
| [`DigOutSound`](../manual/content/keys/digoutsound.md) | [AudioVisual] DigSound | The sound a tunneling vehicle of this type plays as it digs out, in place of DigSound. | Ares |
| [`Drain.Amount`](../manual/content/keys/drain.amount.md) | `0` | Limits how much power a local drain takes from a power plant. | Ares |
| [`Drain.Local`](../manual/content/keys/drain.local.md) | `no` | With yes, a drain involving this object takes only the drained power plant's own power. | Ares |
| [`DrainMoneyDisplay.OnTarget`](../manual/content/keys/drainmoneydisplay.ontarget--aircrafttype.md) | the [AudioVisual] value | Whether this type's drain also shows its credit text over the drained structure. | Phobos |
| [`DrainMoneyDisplay.OnTarget.UseDisplayIncome`](../manual/content/keys/drainmoneydisplay.ontarget.usedisplayincome--aircrafttype.md) | the [AudioVisual] value | Whether the text over a drained structure follows that structure type's DisplayIncome.Houses and DisplayIncome.Offset. | Phobos |
| [`EMP.Modifier`](../manual/content/keys/emp.modifier.md) | 1.0, so the stun lasts the pulse's full duration | Scales how long an EM pulse stuns this object. | Ares |
| [`EMP.Threshold`](../manual/content/keys/emp.threshold.md) | no; a stun never destroys the object | The longest EM pulse stun this object survives; a longer stun destroys it. | Ares |
| [`EmptyReloadAmount`](../manual/content/keys/emptyreloadamount.md) | The value of ReloadAmount | Shots a vehicle with no ammunition left regains when its reload timer runs out. | Ares |
| [`EnemyUIName`](../manual/content/keys/enemyuiname--aircrafttype.md) | none, so such a player sees the generic enemy text | The name a player who is not an ally sees over an object of this type. | Ares |
| [`EngineerRepairAmount`](../manual/content/keys/engineerrepairamount.md) | 0, full health | The health this structure gains from an engineer. | Phobos |
| [`EVA.ElitePromoted`](../manual/content/keys/eva.elitepromoted.md) | `EVA_UnitPromoted` | The EVA line announced when the player's object of this type is promoted to elite. | Ares |
| [`EVA.Lost`](../manual/content/keys/eva.lost.md) | Computed; see the page | The EVA line announced when the player loses an object of this type, or "none" for silence. | Ares |
| [`EVA.VeteranPromoted`](../manual/content/keys/eva.veteranpromoted.md) | `EVA_UnitPromoted` | The EVA line announced when the player's object of this type is promoted to veteran. | Ares |
| [`Experience.AirstrikeModifier`](../manual/content/keys/experience.airstrikemodifier--aircrafttype.md) | `1` | Multiplies the experience the caller of an air strike earns from its planes' kills. | Ares |
| [`Experience.FromAirstrike`](../manual/content/keys/experience.fromairstrike--aircrafttype.md) | `no` | With yes, the object that called an air strike earns the experience of its planes' kills. | Ares |
| [`Experience.FromPassengers`](../manual/content/keys/experience.frompassengers--aircrafttype.md) | `yes` | With no, a kill by a passenger does not promote this open-topped transport. | Ares |
| [`Experience.MindControlSelfModifier`](../manual/content/keys/experience.mindcontrolselfmodifier--aircrafttype.md) | `0%` | The share of a kill's experience a mind controller earns for the kills of its controlled objects. | Ares |
| [`Experience.MindControlVictimModifier`](../manual/content/keys/experience.mindcontrolvictimmodifier--aircrafttype.md) | `100%` | Multiplies the experience an object earns while this mind controller controls it. | Ares |
| [`Experience.PassengerModifier`](../manual/content/keys/experience.passengermodifier--aircrafttype.md) | `1` | Multiplies the experience this transport earns from its passengers' kills. | Ares |
| [`Experience.PromotePassengers`](../manual/content/keys/experience.promotepassengers--aircrafttype.md) | `no` | With yes, an elite transport passes the experience of a passenger's kill to the passenger. | Ares |
| [`Experience.SpawnModifier`](../manual/content/keys/experience.spawnmodifier--aircrafttype.md) | `100%` | Multiplies the experience a craft this spawner launched earns for its kills. | Ares |
| [`Experience.SpawnOwnerModifier`](../manual/content/keys/experience.spawnownermodifier--aircrafttype.md) | `0%` | The share of a spawned craft's kill experience its spawner earns. | Ares |
| [`Explodes.KillPassengers`](../manual/content/keys/explodes.killpassengers--aircrafttype.md) | [General] Explodes.KillPassengers, which is yes by default | With no, the passengers of an exploding object are not killed before it explodes. | Phobos |
| [`FactoryOwners`](../manual/content/keys/factoryowners.md) | `none` | The countries whose factories may build objects of this type. | Ares |
| [`FactoryOwners.Forbidden`](../manual/content/keys/factoryowners.forbidden.md) | `none` | The countries whose factories alone cannot build objects of this type. | Ares |
| [`FactoryPlant.Multiplier`](../manual/content/keys/factoryplant.multiplier.md) | `1.0` | How much of its owner's factory plant discount this type gets. | Ares |
| [`FakeOf`](../manual/content/keys/fakeof--aircrafttype.md) | `none` | The type whose price a decoy of this type shows to the selection commands. | Ares |
| [`FallRate.NoParachute`](../manual/content/keys/fallrate.noparachute--aircrafttype.md) | the stock rate of about 1.4 leptons per frame | How fast an object of this type, falling without a parachute, speeds up. | Ares |
| [`FallRate.NoParachuteMax`](../manual/content/keys/fallrate.noparachutemax--aircrafttype.md) | The [General] NoParachuteMaxFallRate value, -100 in the stock rules | The fastest an object of this type falls with no parachute. | Ares |
| [`FallRate.Parachute`](../manual/content/keys/fallrate.parachute--aircrafttype.md) | 1 lepton per frame, as the stock game falls with a parachute | How fast an object of this type, parachuting, speeds up its fall. | Ares |
| [`FallRate.ParachuteMax`](../manual/content/keys/fallrate.parachutemax--aircrafttype.md) | The [General] ParachuteMaxFallRate value, -3 in the stock rules | The fastest an object of this type falls under a parachute. | Ares |
| [`ForceAAWeapon.Aircraft`](../manual/content/keys/forceaaweapon.aircraft--aircrafttype.md) | `-1` | The weapon the object uses against an aircraft in the air. | Phobos |
| [`ForceAAWeapon.Infantry`](../manual/content/keys/forceaaweapon.infantry--aircrafttype.md) | `-1` | The weapon the object uses against a soldier in the air. | Phobos |
| [`ForceAAWeapon.InRange`](../manual/content/keys/forceaaweapon.inrange--aircrafttype.md) | `none` | Weapon numbers the object uses against a target in the air within the matching distances. | Phobos |
| [`ForceAAWeapon.InRange.ApplyRangeModifiers`](../manual/content/keys/forceaaweapon.inrange.applyrangemodifiers--aircrafttype.md) | [General] ForceAAWeapon.InRange.ApplyRangeModifiers, which is no by default | With yes, the ForceAAWeapon.InRange distances include the firer's attached effect range changes, and an entry without an override uses its weapon's range. | Phobos |
| [`ForceAAWeapon.InRange.Overrides`](../manual/content/keys/forceaaweapon.inrange.overrides--aircrafttype.md) | `none` | The distances, in cells, at which each ForceAAWeapon.InRange entry applies. | Phobos |
| [`ForceAAWeapon.Units`](../manual/content/keys/forceaaweapon.units--aircrafttype.md) | `-1` | The weapon the object uses against a vehicle in the air. | Phobos |
| [`ForceShield.Modifier`](../manual/content/keys/forceshield.modifier.md) | `1` | Multiplies the length of a Force Shield put on an object of this type; 0 or less makes it immune. | Ares |
| [`ForceWeapon.Aircraft`](../manual/content/keys/forceweapon.aircraft--aircrafttype.md) | `-1` | The weapon the object uses against an aircraft. | Phobos |
| [`ForceWeapon.Buildings`](../manual/content/keys/forceweapon.buildings--aircrafttype.md) | `-1` | The weapon the object uses against a structure. | Phobos |
| [`ForceWeapon.Cloaked`](../manual/content/keys/forceweapon.cloaked--aircrafttype.md) | `-1` | The weapon the object uses against a fully cloaked object. | Phobos |
| [`ForceWeapon.Defenses`](../manual/content/keys/forceweapon.defenses--aircrafttype.md) | `-1` | The weapon the object uses against a defensive structure. | Phobos |
| [`ForceWeapon.Disguised`](../manual/content/keys/forceweapon.disguised--aircrafttype.md) | `-1` | The weapon the object uses against a disguised object, such as a spy or a mirage tank. | Phobos |
| [`ForceWeapon.Infantry`](../manual/content/keys/forceweapon.infantry--aircrafttype.md) | `-1` | The weapon the object uses against a soldier. | Phobos |
| [`ForceWeapon.InRange`](../manual/content/keys/forceweapon.inrange--aircrafttype.md) | `none` | Weapon numbers the object uses against a target within the matching distances. | Phobos |
| [`ForceWeapon.InRange.ApplyRangeModifiers`](../manual/content/keys/forceweapon.inrange.applyrangemodifiers--aircrafttype.md) | [General] ForceWeapon.InRange.ApplyRangeModifiers, which is no by default | With yes, the ForceWeapon.InRange distances include the firer's attached effect range changes, and an entry without an override uses its weapon's range. | Phobos |
| [`ForceWeapon.InRange.Overrides`](../manual/content/keys/forceweapon.inrange.overrides--aircrafttype.md) | `none` | The distances, in cells, at which each ForceWeapon.InRange entry applies. | Phobos |
| [`ForceWeapon.InRange.TechnoOnly`](../manual/content/keys/forceweapon.inrange.technoonly--aircrafttype.md) | [General] ForceWeapon.InRange.TechnoOnly, which is yes by default | With no, the ForceWeapon.InRange and ForceAAWeapon.InRange lists also apply when the object targets a cell. | Phobos |
| [`ForceWeapon.Naval.Decloaked`](../manual/content/keys/forceweapon.naval.decloaked--aircrafttype.md) | `-1` | The weapon the object uses against a naval object that can cloak and is uncloaked at the moment. | Phobos |
| [`ForceWeapon.Naval.Units`](../manual/content/keys/forceweapon.naval.units--aircrafttype.md) | `-1` | The weapon the object uses against a naval vehicle. | Phobos |
| [`ForceWeapon.UnderEMP`](../manual/content/keys/forceweapon.underemp--aircrafttype.md) | `-1` | The weapon the object uses against an object that an EMP has disabled. | Phobos |
| [`ForceWeapon.Units`](../manual/content/keys/forceweapon.units--aircrafttype.md) | `-1` | The weapon the object uses against a vehicle. | Phobos |
| [`Gattling.Cycle`](../manual/content/keys/gattling.cycle.md) | `no` | With yes, a gattling weapon that finishes its last stage starts again at the first. | Ares |
| [`GroupAs`](../manual/content/keys/groupas.md) | none; the type is grouped under its own ID | Names the group the type select commands put this type in. | Ares |
| [`Harvester.LongScan`](../manual/content/keys/harvester.longscan.md) | `[General]` `TiberiumLongScan` for a harvester, `SlaveMinerLongScan` for a slave miner | How far in cells this ore gatherer looks for a new ore field. | Ares |
| [`Harvester.ShortScan`](../manual/content/keys/harvester.shortscan.md) | Computed; see the page | How far in cells this ore gatherer looks for more ore close by. | Ares |
| [`HealthBar.Hide`](../manual/content/keys/healthbar.hide.md) | `no` | Stops the health bar from being drawn over objects of this type. | Ares, Phobos |
| [`HunterSeeker.Ignore`](../manual/content/keys/hunterseeker.ignore.md) | `no` | Keeps a hunter-seeker drone from choosing objects of this type as its target. | Ares |
| [`ImmuneToAbduction`](../manual/content/keys/immunetoabduction.md) | `no` | With yes, an Abductor weapon cannot take this object aboard and deals its ordinary damage instead. | Ares |
| [`ImmuneToBerserk`](../manual/content/keys/immunetoberserk--aircrafttype.md) | Computed; see the page | Whether Psychedelic warheads, such as Chaos Gas, cannot drive an object of this type berserk. | Ares |
| [`ImmuneToCrit`](../manual/content/keys/immunetocrit--aircrafttype.md) | `no` | With yes, critical hits never land on the object. | Phobos |
| [`ImmuneToEMP`](../manual/content/keys/immunetoemp.md) | Depends; see the page | Stops an EM pulse from stunning, powering off, downing or destroying objects of this type. | OpenTS |
| [`InitialPayload.Nums`](../manual/content/keys/initialpayload.nums--aircrafttype.md) | one of each type | How many of each InitialPayload.Types entry a new object carries. | Ares |
| [`InitialPayload.Types`](../manual/content/keys/initialpayload.types--aircrafttype.md) | none, so the object starts empty | The soldiers and vehicles a new transport, bunker or reactor already carries. | Ares |
| [`Insignia`](../manual/content/keys/insignia.md) | `PIPS.SHP` | The shape file that supplies the rank insignia frames of an object type, for all three ranks at once. | Ares, Phobos |
| [`Insignia.ShowEnemy`](../manual/content/keys/insignia.showenemy.md) | [General] EnemyInsignia, which is yes when it is also absent | Whether a player not allied with the owner sees this object type's rank insignia. | Ares, Phobos |
| [`InsigniaFrame`](../manual/content/keys/insigniaframe.md) | `-1` | The insignia frame an object type shows for all three ranks, or for one rank through the rank keys. | Ares, Phobos |
| [`InsigniaFrames`](../manual/content/keys/insigniaframes.md) | `none` | The insignia frames of an object type's rookie, veteran and elite ranks, as a comma-separated list. | Ares, Phobos |
| [`Interceptor`](../manual/content/keys/interceptor--aircrafttype.md) | `no` | With yes, the object shoots at Interceptable projectiles in its guard range. | Phobos |
| [`Interceptor.ApplyFirepowerMult`](../manual/content/keys/interceptor.applyfirepowermult--aircrafttype.md) | [CombatDamage] Interceptor.ApplyFirepowerMult, which is yes by default | With no, a shot at a projectile carries the weapon's plain Damage, without the firer's firepower bonuses. | Phobos |
| [`Interceptor.CanTargetHouses`](../manual/content/keys/interceptor.cantargethouses--aircrafttype.md) | `enemies` | Whose projectiles the interceptor shoots at, judged by the house that fired them. | Phobos |
| [`Interceptor.DeleteOnIntercept`](../manual/content/keys/interceptor.deleteonintercept--aircrafttype.md) | The projectile's Interceptable.DeleteOnIntercept | With yes, a projectile this interceptor shoots down vanishes without bursting. | Phobos |
| [`Interceptor.EliteGuardRange`](../manual/content/keys/interceptor.eliteguardrange--aircrafttype.md) | Interceptor.GuardRange | The farthest, in cells, an elite interceptor shoots at a projectile. | Phobos |
| [`Interceptor.EliteMinimumGuardRange`](../manual/content/keys/interceptor.eliteminimumguardrange--aircrafttype.md) | Interceptor.MinimumGuardRange | The nearest, in cells, an elite interceptor shoots at a projectile. | Phobos |
| [`Interceptor.GuardRange`](../manual/content/keys/interceptor.guardrange--aircrafttype.md) | `0` | The farthest, in cells, an interceptor shoots at a projectile. | Phobos |
| [`Interceptor.GuardRange.IsCylindrical`](../manual/content/keys/interceptor.guardrange.iscylindrical--aircrafttype.md) | [CombatDamage] Interceptor.GuardRange.IsCylindrical, which is no by default | With yes, the interceptor's guard ranges ignore how high a projectile is. | Phobos |
| [`Interceptor.KeepIntact`](../manual/content/keys/interceptor.keepintact--aircrafttype.md) | `no` | With yes, a projectile this interceptor hits keeps flying. | Phobos |
| [`Interceptor.MinimumGuardRange`](../manual/content/keys/interceptor.minimumguardrange--aircrafttype.md) | `0` | The nearest, in cells, an interceptor shoots at a projectile. | Phobos |
| [`Interceptor.RookieGuardRange`](../manual/content/keys/interceptor.rookieguardrange--aircrafttype.md) | Interceptor.GuardRange | The farthest, in cells, a rookie interceptor shoots at a projectile. | Phobos |
| [`Interceptor.RookieMinimumGuardRange`](../manual/content/keys/interceptor.rookieminimumguardrange--aircrafttype.md) | Interceptor.MinimumGuardRange | The nearest, in cells, a rookie interceptor shoots at a projectile. | Phobos |
| [`Interceptor.TargetingDelay`](../manual/content/keys/interceptor.targetingdelay--aircrafttype.md) | `1` | The frames between an interceptor's looks for a projectile to shoot at. | Phobos |
| [`Interceptor.VeteranGuardRange`](../manual/content/keys/interceptor.veteranguardrange--aircrafttype.md) | Interceptor.GuardRange | The farthest, in cells, a veteran interceptor shoots at a projectile. | Phobos |
| [`Interceptor.VeteranMinimumGuardRange`](../manual/content/keys/interceptor.veteranminimumguardrange--aircrafttype.md) | Interceptor.MinimumGuardRange | The nearest, in cells, a veteran interceptor shoots at a projectile. | Phobos |
| [`Interceptor.Weapon`](../manual/content/keys/interceptor.weapon--aircrafttype.md) | `0` | The weapon slot, 0 for the primary and 1 for the secondary, the interceptor shoots projectiles with. | Phobos |
| [`Interceptor.WeaponCumulativeDamage`](../manual/content/keys/interceptor.weaponcumulativedamage--aircrafttype.md) | `no` | With yes, the override weapon's damage is added to the hit projectile's own. | Phobos |
| [`Interceptor.WeaponOverride`](../manual/content/keys/interceptor.weaponoverride--aircrafttype.md) | The projectile's Interceptable.WeaponOverride | A weapon whose damage and warhead a projectile this interceptor hits takes on. | Phobos |
| [`Interceptor.WeaponReplaceProjectile`](../manual/content/keys/interceptor.weaponreplaceprojectile--aircrafttype.md) | `no` | With yes, the override weapon's projectile and speed replace the hit projectile's. | Phobos |
| [`IronCurtain.Modifier`](../manual/content/keys/ironcurtain.modifier.md) | `1` | Multiplies the length of an Iron Curtain put on an object of this type; 0 makes it immune. | Ares |
| [`IsVehicleTransport`](../manual/content/keys/isvehicletransport.md) | `yes` | Lets vehicles board this transport as well as infantry. | OpenTS |
| [`KeepAlive`](../manual/content/keys/keepalive.md) | Depends; see the page | Whether owning an object of this type keeps a player in the game. | Ares |
| [`LowSelectionPriority`](../manual/content/keys/lowselectionpriority--aircrafttype.md) | `no` | With yes, a drag selection leaves this object out when it caught others. | Phobos |
| [`MaxPips`](../manual/content/keys/maxpips.md) | Depends; see the page | How many pips a selected object's pip row holds. | OpenYR |
| [`Mechanic`](../manual/content/keys/mechanic.md) | `no` | Turns a healing weapon away from infantry and onto vehicles. | OpenYR |
| [`MindControl.IgnoreSize`](../manual/content/keys/mindcontrol.ignoresize--aircrafttype.md) | the [General] value | With no, this controller counts each unit by its MindControlSize instead of as one slot. | Phobos |
| [`MindControlLink.VisibleToHouse`](../manual/content/keys/mindcontrollink.visibletohouse--aircrafttype.md) | the [General] value | Which players see the links between this controller and the units it holds. | Phobos |
| [`MindControlRangeLimit`](../manual/content/keys/mindcontrolrangelimit.md) | -1, no limit | The distance in cells beyond which this mind controller loses a unit it holds. | Phobos |
| [`MindControlSize`](../manual/content/keys/mindcontrolsize.md) | `1` | How many control slots this object fills when a controller that counts sizes takes it. | Phobos |
| [`MultiMindControl.ReleaseVictim`](../manual/content/keys/multimindcontrol.releasevictim--aircrafttype.md) | the [General] value | With yes, a full controller with several slots lets go of its oldest units to take a new one. | Phobos |
| [`NoAmmoAmount`](../manual/content/keys/noammoamount--aircrafttype.md) | 0, so NoAmmoWeapon takes over when the ammunition is gone | The ammunition at or below which NoAmmoWeapon takes over. | Ares |
| [`NoAmmoWeapon`](../manual/content/keys/noammoweapon--aircrafttype.md) | -1, so the weapons are used as usual | The only weapon an object with limited ammunition fires once its ammunition is low. | Ares |
| [`NoManualEnter`](../manual/content/keys/nomanualenter--aircrafttype.md) | `no` | With yes, a player's order cannot load a soldier or vehicle into this transport. | Ares |
| [`NoManualFire`](../manual/content/keys/nomanualfire.md) | `no` | With yes, the player cannot give an object of this type a target. | Ares |
| [`NoManualMove`](../manual/content/keys/nomanualmove--aircrafttype.md) | `no` | With yes, the player cannot order this object to move, nor a structure of this type to undeploy. | Phobos |
| [`NoManualUnload`](../manual/content/keys/nomanualunload--aircrafttype.md) | `no` | With yes, the player cannot unload this vehicle or aircraft by hand. | Ares |
| [`NoQueueUpToEnter`](../manual/content/keys/noqueueuptoenter--aircrafttype.md) | the [General] value | Soldiers and vehicles board a vehicle transport of this type as soon as they come close to it. | Phobos |
| [`NoQueueUpToEnter.BoardDistance`](../manual/content/keys/noqueueuptoenter.boarddistance--aircrafttype.md) | the [General] value | How close, in leptons, a passenger has to be to board this transport at once when NoQueueUpToEnter is on. | Phobos |
| [`NoQueueUpToUnload`](../manual/content/keys/noqueueuptounload--aircrafttype.md) | the [General] value | A vehicle transport of this type unloads all its passengers in one frame. | Phobos |
| [`OmniCrusher.Aggressive`](../manual/content/keys/omnicrusher.aggressive--aircrafttype.md) | `yes` | With no, an OmniCrusher vehicle does not drive at its target to flatten it. | Ares |
| [`OmniHealer`](../manual/content/keys/omnihealer.md) | `no` | Lets a healing weapon mend infantry and vehicles alike. | OpenYR |
| [`OpenTopped.CheckTransportDisableWeapons`](../manual/content/keys/opentopped.checktransportdisableweapons--aircrafttype.md) | the [General] value | With yes, passengers firing out of this open-topped transport hold fire while its weapons are disabled. | Phobos |
| [`OpenTopped.DamageMultiplier`](../manual/content/keys/opentopped.damagemultiplier--aircrafttype.md) | The [CombatDamage] OpenToppedDamageMultiplier= value | `OpenTopped.DamageMultiplier` multiplies the damage of each shot a passenger fires from this `OpenTopped=yes` transport. | Phobos |
| [`OpenTopped.IgnoreRangefinding`](../manual/content/keys/opentopped.ignorerangefinding--aircrafttype.md) | the [General] value | With yes, this open-topped transport keeps its own weapon range when it carries passengers. | Phobos |
| [`OpenTopped.RangeBonus`](../manual/content/keys/opentopped.rangebonus--aircrafttype.md) | The [CombatDamage] OpenToppedRangeBonus= value | `OpenTopped.RangeBonus` sets how many whole cells beyond its weapons' `Range` a passenger can fire from this `OpenTopped=yes` transport. | Phobos |
| [`OpenTopped.UseTransportRangeModifiers`](../manual/content/keys/opentopped.usetransportrangemodifiers--aircrafttype.md) | the [General] value | With yes, passengers firing out of this open-topped transport take its attached effects’ weapon range modifiers. | Phobos |
| [`OpenTopped.WarpDistance`](../manual/content/keys/opentopped.warpdistance--aircrafttype.md) | The [CombatDamage] OpenToppedWarpDistance= value | `OpenTopped.WarpDistance` sets how far, in cells, a temporal firer riding this `OpenTopped=yes` transport can hold its target before it lets go. | Phobos |
| [`OpenTransport.DamageMultiplier`](../manual/content/keys/opentransport.damagemultiplier--aircrafttype.md) | The [CombatDamage] OpenTransport.DamageMultiplier= value | `OpenTransport.DamageMultiplier` multiplies the damage of each shot this object fires from any `OpenTopped=yes` transport. | Phobos |
| [`OpenTransport.RangeBonus`](../manual/content/keys/opentransport.rangebonus--aircrafttype.md) | The [CombatDamage] OpenTransport.RangeBonus= value | `OpenTransport.RangeBonus` adds whole cells to this object's weapon range while it fires from any `OpenTopped=yes` transport. | Phobos |
| [`Operator`](../manual/content/keys/operator.md) | empty, so the object needs no operator | Shuts an object down while none of the listed types, or no passenger at all, is aboard. | Ares |
| [`Parachute.Anim`](../manual/content/keys/parachute.anim.md) | [General] Parachute | The canopy animation drawn above a paradropped object of this type. | Ares |
| [`PassengerDeletion.AllowedHouses`](../manual/content/keys/passengerdeletion.allowedhouses--aircrafttype.md) | `all` | Whose passengers the transport erases, judged from the transport's owner. | Phobos |
| [`PassengerDeletion.Anim`](../manual/content/keys/passengerdeletion.anim--aircrafttype.md) | `none` | Animations, one picked at random, played at the transport each time it erases a passenger. | Phobos |
| [`PassengerDeletion.CostMultiplier`](../manual/content/keys/passengerdeletion.costmultiplier--aircrafttype.md) | `1.0` | The multiplier on a passenger's Cost for PassengerDeletion.UseCostAsRate. | Phobos |
| [`PassengerDeletion.CostRateCap`](../manual/content/keys/passengerdeletion.costratecap--aircrafttype.md) | `-1` | The most frames a passenger takes to erase with PassengerDeletion.UseCostAsRate; a negative value sets no cap. | Phobos |
| [`PassengerDeletion.DisplaySoylent`](../manual/content/keys/passengerdeletion.displaysoylent--aircrafttype.md) | `no` | With yes, the money an erased passenger gives is shown over the transport. | Phobos |
| [`PassengerDeletion.DisplaySoylentOffset`](../manual/content/keys/passengerdeletion.displaysoylentoffset--aircrafttype.md) | `0,0` | The pixels, as X,Y, that the refund text of an erased passenger moves from the transport's centre. | Phobos |
| [`PassengerDeletion.DisplaySoylentToHouses`](../manual/content/keys/passengerdeletion.displaysoylenttohouses--aircrafttype.md) | `all` | Which players see the PassengerDeletion.DisplaySoylent amount, judged from the transport's owner. | Phobos |
| [`PassengerDeletion.DontScore`](../manual/content/keys/passengerdeletion.dontscore--aircrafttype.md) | `no` | With yes, an erased passenger counts as killed by nobody. | Phobos |
| [`PassengerDeletion.Rate`](../manual/content/keys/passengerdeletion.rate--aircrafttype.md) | `0` | The frames the transport takes to erase one passenger; 0 erases none. | Phobos |
| [`PassengerDeletion.Rate.SizeMultiply`](../manual/content/keys/passengerdeletion.rate.sizemultiply--aircrafttype.md) | `yes` | With yes, PassengerDeletion.Rate is multiplied by the passenger's Size. | Phobos |
| [`PassengerDeletion.ReportSound`](../manual/content/keys/passengerdeletion.reportsound--aircrafttype.md) | `none` | A sound played at the transport each time it erases a passenger. | Phobos |
| [`PassengerDeletion.Soylent`](../manual/content/keys/passengerdeletion.soylent--aircrafttype.md) | `no` | With yes, the transport's owner gets money for each erased passenger. | Phobos |
| [`PassengerDeletion.SoylentAllowedHouses`](../manual/content/keys/passengerdeletion.soylentallowedhouses--aircrafttype.md) | `enemies` | Whose erased passengers give money, judged from the transport's owner. | Phobos |
| [`PassengerDeletion.SoylentMultiplier`](../manual/content/keys/passengerdeletion.soylentmultiplier--aircrafttype.md) | `1.0` | The multiplier on the money PassengerDeletion.Soylent gives. | Phobos |
| [`PassengerDeletion.UnderEMP`](../manual/content/keys/passengerdeletion.underemp--aircrafttype.md) | `no` | With yes, the transport keeps erasing passengers while an EMP disables it or it is deactivated. | Phobos |
| [`PassengerDeletion.UseCostAsRate`](../manual/content/keys/passengerdeletion.usecostasrate--aircrafttype.md) | `no` | With yes, a passenger takes as many frames to erase as its Cost. | Phobos |
| [`Passengers.Allowed`](../manual/content/keys/passengers.allowed--aircrafttype.md) | none, so any type that fits is taken | The only passenger types this transport takes. | Ares |
| [`Passengers.BySize`](../manual/content/keys/passengers.bysize--aircrafttype.md) | yes, so a passenger takes as many places as its Size | With no, every passenger takes one place of Passengers, whatever its Size. | Ares |
| [`Passengers.Disallowed`](../manual/content/keys/passengers.disallowed--aircrafttype.md) | none, so no type is refused for its name | The passenger types this transport refuses. | Ares |
| [`PassengerTurret`](../manual/content/keys/passengerturret.md) | `no` | With yes, a multi-turret vehicle shows the turret numbered by how many passengers it carries. | Ares |
| [`PoweredBy`](../manual/content/keys/poweredby.md) | empty, so the vehicle needs no structure | Shuts a vehicle down while its owner has no working structure of the listed types. | Ares |
| [`Prerequisite.StolenTechs`](../manual/content/keys/prerequisite.stolentechs.md) | `none` | The kinds of stolen technology a house must have before it can build this type. | Ares |
| [`Promote.EliteExperience`](../manual/content/keys/promote.eliteexperience.md) | `0.0` | The experience, in ranks, an object gains after Promote.EliteType changes its type. | Ares |
| [`Promote.EliteFlash`](../manual/content/keys/promote.eliteflash.md) | [AudioVisual] EliteFlashTimer | How many frames an object of this type flashes after it becomes elite. | Ares |
| [`Promote.EliteSound`](../manual/content/keys/promote.elitesound.md) | [AudioVisual] UpgradeEliteSound, which is none when it is also absent | The sound played at one of the player's objects of this type as it becomes elite. | Ares, Phobos |
| [`Promote.IncludePassengers`](../manual/content/keys/promote.includepassengers.md) | `no` | With yes, every Trainable passenger takes this transport's rank whenever that rank changes. | Ares |
| [`Promote.IncludeSpawns`](../manual/content/keys/promote.includespawns--aircrafttype.md) | the [General] value | With yes, the aircraft this object spawns are raised to its rank. | Phobos |
| [`Promote.VeteranExperience`](../manual/content/keys/promote.veteranexperience.md) | `0.0` | The experience, in ranks, an object gains after Promote.VeteranType changes its type. | Ares |
| [`Promote.VeteranFlash`](../manual/content/keys/promote.veteranflash.md) | [AudioVisual] VeteranFlashTimer | How many frames an object of this type flashes after it becomes a veteran. | Ares |
| [`Promote.VeteranSound`](../manual/content/keys/promote.veteransound.md) | [AudioVisual] UpgradeVeteranSound, which is none when it is also absent | The sound played at one of the player's objects of this type as it becomes a veteran. | Ares, Phobos |
| [`ProtectedDriver`](../manual/content/keys/protecteddriver.md) | `no` | With yes, KillDriver warheads leave this vehicle's driver alone. | Ares |
| [`ProtectedDriver.MinHealth`](../manual/content/keys/protecteddriver.minhealth.md) | Depends; see the page | The share of its health at or below which a KillDriver warhead can take this vehicle's driver. | Ares |
| [`RadarJamRadius`](../manual/content/keys/radarjamradius--aircrafttype.md) | 0, so the object jams nothing | The cells around an object within which it jams enemy radar structures. | Ares |
| [`RadialIndicatorRadius`](../manual/content/keys/radialindicatorradius.md) | Computed; see the page | The radius in cells of the ring drawn around an object of this type while it is selected or placed. | Ares |
| [`ReloadAmount`](../manual/content/keys/reloadamount.md) | `1` | Shots a vehicle regains each time its reload timer runs out. | Ares |
| [`RevengeWeapon`](../manual/content/keys/revengeweapon--aircrafttype.md) | `none` | A weapon set off on the object that destroys an object of this type. | Phobos |
| [`RevengeWeapon.AffectsHouse`](../manual/content/keys/revengeweapon.affectshouse--aircrafttype.md) | `all` | The houses whose objects set off the RevengeWeapon by destroying an object of this type, judged from its owner. | Phobos |
| [`RevengeWeapon.AffectsHouses`](../manual/content/keys/revengeweapon.affectshouses--aircrafttype.md) | `all` | The older Phobos name of RevengeWeapon.AffectsHouse. | Phobos |
| [`ReversedAs`](../manual/content/keys/reversedas.md) | none; grinding teaches the object's own type | Names the type that grinding up an object of this type teaches in place of its own. | Ares |
| [`ScrapExplosion`](../manual/content/keys/scrapexplosion.md) | (none) | The animations a destroyed object leaves behind while scrap wreckage is switched on. | OpenTS |
| [`SecretLab.ForbiddenHouses`](../manual/content/keys/secretlab.forbiddenhouses.md) | None | The countries a tech secret lab may not give this type to, under Ares rules. | Ares |
| [`SecretLab.RequiredHouses`](../manual/content/keys/secretlab.requiredhouses.md) | Every country | The countries a tech secret lab may give this type to, under Ares rules. | Ares |
| [`SelfHealing.Amount`](../manual/content/keys/selfhealing.amount--aircrafttype.md) | Inherited; see the page | The strength one self-healing step restores to this type, whatever its rank. | Ares |
| [`SelfHealing.CombatDelay`](../manual/content/keys/selfhealing.combatdelay--aircrafttype.md) | `0` | The frames after a damaging hit during which this type does not heal itself. | Ares |
| [`SelfHealing.EliteAmount`](../manual/content/keys/selfhealing.eliteamount--aircrafttype.md) | The SelfHealing.Amount, else SelfHealingStep, else the SelfHealStep of [General], else 1 | The strength one self-healing step restores while this type is elite. | Ares |
| [`SelfHealing.EliteMax`](../manual/content/keys/selfhealing.elitemax--aircrafttype.md) | Inherited; see the page | The share of its strength up to which this type heals itself while elite. | Ares |
| [`SelfHealing.Max`](../manual/content/keys/selfhealing.max--aircrafttype.md) | Inherited; see the page | The share of its strength up to which this type heals itself, whatever its rank. | Ares |
| [`SelfHealing.Rate`](../manual/content/keys/selfhealing.rate--aircrafttype.md) | The rate that SelfHealingRate, SelfHealRate or RepairRate gives | The minutes between the self-healing steps of this type. | Ares |
| [`SelfHealing.RookieAmount`](../manual/content/keys/selfhealing.rookieamount--aircrafttype.md) | The SelfHealing.Amount, else SelfHealingStep, else the SelfHealStep of [General], else 1 | The strength one self-healing step restores while this type is rookie. | Ares |
| [`SelfHealing.RookieMax`](../manual/content/keys/selfhealing.rookiemax--aircrafttype.md) | Inherited; see the page | The share of its strength up to which this type heals itself while rookie. | Ares |
| [`SelfHealing.VeteranAmount`](../manual/content/keys/selfhealing.veteranamount--aircrafttype.md) | The SelfHealing.Amount, else SelfHealingStep, else the SelfHealStep of [General], else 1 | The strength one self-healing step restores while this type is veteran. | Ares |
| [`SelfHealing.VeteranMax`](../manual/content/keys/selfhealing.veteranmax--aircrafttype.md) | Inherited; see the page | The share of its strength up to which this type heals itself while veteran. | Ares |
| [`SelfHealingCap`](../manual/content/keys/selfhealingcap.md) | `-1` | The share of maximum strength at which this type stops healing itself. | OpenTS |
| [`SelfHealingRate`](../manual/content/keys/selfhealingrate.md) | `-1` | The interval between this type's self-healing ticks. | OpenTS |
| [`SelfHealingStep`](../manual/content/keys/selfhealingstep.md) | `-1` | The strength one self-healing tick restores to this type. | OpenTS |
| [`SensorArray.Warn`](../manual/content/keys/sensorarray.warn.md) | `yes` | With no, detecting an object of this type raises no radar event. | Ares |
| [`ShieldType`](../manual/content/keys/shieldtype--aircrafttype.md) | `none` | The shield type an object of this type starts with. | Phobos |
| [`SlamSound`](../manual/content/keys/slamsound.md) | [AudioVisual] BuildingSlam | The sound played to the owner when a structure of this type is placed on the map. | Ares |
| [`Survivor.ElitePassengerChance`](../manual/content/keys/survivor.elitepassengerchance.md) | `-1` | The odds in percent that each passenger of this elite transport survives its destruction. | Ares |
| [`Survivor.ElitePilotChance`](../manual/content/keys/survivor.elitepilotchance.md) | [General] CrewEscape, as a fraction | The odds in percent that each pilot of a destroyed elite vehicle of this type escapes. | Ares |
| [`Survivor.Pilots`](../manual/content/keys/survivor.pilots.md) | One for a Crewed=yes type that declares no Passengers capacity, otherwise none | How many pilots try to step out of this vehicle type when it is destroyed. | Ares |
| [`Survivor.RookiePassengerChance`](../manual/content/keys/survivor.rookiepassengerchance.md) | `-1` | The odds in percent that each passenger of this rookie transport survives its destruction. | Ares |
| [`Survivor.RookiePilotChance`](../manual/content/keys/survivor.rookiepilotchance.md) | [General] CrewEscape, as a fraction | The odds in percent that each pilot of a destroyed rookie vehicle of this type escapes. | Ares |
| [`Survivor.Side0`](../manual/content/keys/survivor.side0.md) | The owning side's crew type, as AlliedCrew, SovietCrew or ThirdCrew gives it | The infantry type that survives this object when its owner is on place 0 of [Sides]. | Ares |
| [`Survivor.Side1`](../manual/content/keys/survivor.side1.md) | The owning side's crew type, as AlliedCrew, SovietCrew or ThirdCrew gives it | The infantry type that survives this object when its owner is on place 1 of [Sides]. | Ares |
| [`Survivor.Side2`](../manual/content/keys/survivor.side2.md) | The owning side's crew type, as AlliedCrew, SovietCrew or ThirdCrew gives it | The infantry type that survives this object when its owner is on place 2 of [Sides]. | Ares |
| [`Survivor.Side3`](../manual/content/keys/survivor.side3.md) | The owning side's crew type, as AlliedCrew, SovietCrew or ThirdCrew gives it | The infantry type that survives this object when its owner is on place 3 of [Sides]. | Ares |
| [`Survivor.VeteranPassengerChance`](../manual/content/keys/survivor.veteranpassengerchance.md) | `-1` | The odds in percent that each passenger of this veteran transport survives its destruction. | Ares |
| [`Survivor.VeteranPilotChance`](../manual/content/keys/survivor.veteranpilotchance.md) | [General] CrewEscape, as a fraction | The odds in percent that each pilot of a destroyed veteran vehicle of this type escapes. | Ares |
| [`TiberiumRemains`](../manual/content/keys/tiberiumremains.md) | `TiberiumHeal` when `[General]` `TiberiumHealEnabled=yes`, else no | Leaves tiberium around the spot where an object of this type is destroyed. | Ares |
| [`TurretROT`](../manual/content/keys/turretrot.md) | The type's ROT | The turret's own rate of turn, separate from ROT. | Ares |
| [`VehicleThief.Allowed`](../manual/content/keys/vehiclethief.allowed.md) | `yes` | Whether a vehicle thief can take vehicles of this type. | Ares, Phobos |
| [`VeteranCritChance`](../manual/content/keys/veterancritchance--aircrafttype.md) | [General] VeteranCritChance, which is 1 by default | The multiplier on the critical hit chance of this object's warheads once it has the CRITCHANCE ability. | Phobos |
| [`VoiceAirstrikeAbort`](../manual/content/keys/voiceairstrikeabort.md) | The aircraft type's value, then [AudioVisual] AirstrikeAbortSound | The sound played when a designator of this type, or one calling aircraft of this type, is lost while its airstrike is out. | Ares |
| [`VoiceAirstrikeAttack`](../manual/content/keys/voiceairstrikeattack.md) | The aircraft type's value, then [AudioVisual] AirstrikeAttackVoice | The sound played when the player calls an airstrike that this designator or aircraft type takes part in. | Ares |
| [`WaterImage`](../manual/content/keys/waterimage.md) | `none` | The vehicle type a vehicle of this type is drawn as while it is on water. | Ares |

### OverlayType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`BuildableOver`](../manual/content/keys/buildableover.md) | `no` | Lets structures be placed on cells that hold this overlay. | OpenTS |

### ParticleSystemType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AdjustTargetCoordsOnRotation`](../manual/content/keys/adjusttargetcoordsonrotation--particlesystemtype.md) | `no` | Set to false to stop BehavesLike=Fire particle systems from shifting their target coordinates when the firer rotates. | Phobos |

### ParticleType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Gas.MaxDriftSpeed`](../manual/content/keys/gas.maxdriftspeed--particletype.md) | `2` | Maximum drift speed of a BehavesLike=Gas particle. | Phobos |
| [`Palette`](../manual/content/keys/palette--particletype.md) | the animation palette | The palette file a gas, smoke or fire particle is drawn with. | Ares |

### RadiationType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`RadApplicationDelay`](../manual/content/keys/radapplicationdelay--radiationtype.md) | the value in `[Radiation]` | The frames between two doses of radiation. | Phobos |
| [`RadApplicationDelay.Building`](../manual/content/keys/radapplicationdelay.building--radiationtype.md) | the value in `[Radiation]` | The frames between two doses of radiation for a structure. | Phobos |
| [`RadBuildingDamageMaxCount`](../manual/content/keys/radbuildingdamagemaxcount--radiationtype.md) | the value in `[Radiation]` | The most cells of a structure that one patch of radiation hurts it through at a time. | Phobos |
| [`RadColor`](../manual/content/keys/radcolor--radiationtype.md) | the value in `[Radiation]` | The color of the glow. | Phobos |
| [`RadDurationMultiple`](../manual/content/keys/raddurationmultiple--radiationtype.md) | the value in `[Radiation]` | The frames a patch lasts for each point of its level. | Phobos |
| [`RadHasInvoker`](../manual/content/keys/radhasinvoker--radiationtype.md) | the value in `[Radiation]` | Whether the damage of the radiation counts for the object that left it, while that object is alive. | Phobos |
| [`RadHasOwner`](../manual/content/keys/radhasowner--radiationtype.md) | the value in `[Radiation]` | Whether the damage of the radiation counts for the house whose weapon left it. | Phobos |
| [`RadLevelDelay`](../manual/content/keys/radleveldelay--radiationtype.md) | the value in `[Radiation]` | The frames between two steps in which the radiation fades. | Phobos |
| [`RadLevelFactor`](../manual/content/keys/radlevelfactor--radiationtype.md) | the value in `[Radiation]` | The damage of each point of radiation. | Phobos |
| [`RadLevelMax`](../manual/content/keys/radlevelmax--radiationtype.md) | the value in `[Radiation]` | The most radiation of this kind a cell counts when it does damage. | Phobos |
| [`RadLightDelay`](../manual/content/keys/radlightdelay--radiationtype.md) | the value in `[Radiation]` | The frames between two steps in which the glow fades. | Phobos |
| [`RadLightFactor`](../manual/content/keys/radlightfactor--radiationtype.md) | the value in `[Radiation]` | The brightness of the glow for each point of radiation. | Phobos |
| [`RadSiteWarhead`](../manual/content/keys/radsitewarhead--radiationtype.md) | the value in `[Radiation]` | The warhead of the damage. | Phobos |
| [`RadSiteWarhead.Detonate`](../manual/content/keys/radsitewarhead.detonate--radiationtype.md) | the value in `[Radiation]` | Whether the warhead goes off at each object in the radiation in place of plain damage. | Phobos |
| [`RadSiteWarhead.Detonate.Full`](../manual/content/keys/radsitewarhead.detonate.full--radiationtype.md) | the value in `[Radiation]` | Whether the warhead set off at an object does all it can, or only its area damage. | Phobos |
| [`RadTintFactor`](../manual/content/keys/radtintfactor--radiationtype.md) | the value in `[Radiation]` | The strength of the color of the glow. | Phobos |

### ShieldType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AbsorbOverDamage`](../manual/content/keys/absorboverdamage--shieldtype.md) | `no` | With yes, a hit that breaks the shield passes nothing left over to the object. | Phobos |
| [`AbsorbPercent`](../manual/content/keys/absorbpercent--shieldtype.md) | `1.0` | The share of a hit, after the shield armor, that the shield takes. | Phobos |
| [`ApplyArmorMult`](../manual/content/keys/applyarmormult--shieldtype.md) | [CombatDamage] ShieldApplyArmorMult, which is no by default | With yes, the shield's damage is divided by its object's armor multipliers. | Phobos |
| [`Armor`](../manual/content/keys/armor--shieldtype.md) | `none` | An object type's armor class, or on a country or a difficulty setting a figure that changes no damage. | Phobos |
| [`BreakAnim`](../manual/content/keys/breakanim--shieldtype.md) | `none` | Animations, one picked at random, played when the shield breaks. | Phobos |
| [`BreakWeapon`](../manual/content/keys/breakweapon--shieldtype.md) | `none` | A weapon set off at the object when its shield breaks. | Phobos |
| [`HitAnim`](../manual/content/keys/hitanim--shieldtype.md) | `none` | Animations, one picked at random, played when a hit damages the shield without breaking it. | Phobos |
| [`HitFlash`](../manual/content/keys/hitflash--shieldtype.md) | `no` | With yes, a hit that damages the shield without breaking it makes a light flash. | Phobos |
| [`HitFlash.Black`](../manual/content/keys/hitflash.black--shieldtype.md) | `no` | With yes, the colour keys of a shield's hit flash are ignored. | Phobos |
| [`HitFlash.Blue`](../manual/content/keys/hitflash.blue--shieldtype.md) | `yes` | With no, a shield's hit flash leaves out blue. | Phobos |
| [`HitFlash.FixedSize`](../manual/content/keys/hitflash.fixedsize--shieldtype.md) | Twice the damage the shield took | The damage figure that sizes a shield's hit flash, in place of twice the shield's damage. | Phobos |
| [`HitFlash.Green`](../manual/content/keys/hitflash.green--shieldtype.md) | `yes` | With no, a shield's hit flash leaves out green. | Phobos |
| [`HitFlash.Red`](../manual/content/keys/hitflash.red--shieldtype.md) | `yes` | With no, a shield's hit flash leaves out red. | Phobos |
| [`ImmuneToBerserk`](../manual/content/keys/immunetoberserk--shieldtype.md) | `no` | With yes, a Psychedelic warhead no longer goes through the shield. | Phobos |
| [`ImmuneToCrit`](../manual/content/keys/immunetocrit--shieldtype.md) | `no` | With yes, critical hits never land on an object while this shield is up. | Phobos |
| [`InheritArmor.Allowed`](../manual/content/keys/inheritarmor.allowed--shieldtype.md) | `none` | The object types whose armor an InheritArmorFromTechno shield takes; empty for every type. | Phobos |
| [`InheritArmor.Disallowed`](../manual/content/keys/inheritarmor.disallowed--shieldtype.md) | `none` | The object types whose armor an InheritArmorFromTechno shield never takes. | Phobos |
| [`InheritArmorFromTechno`](../manual/content/keys/inheritarmorfromtechno--shieldtype.md) | `no` | With yes, the shield has its object's own armor instead of its type's Armor. | Phobos |
| [`InitialStrength`](../manual/content/keys/initialstrength--shieldtype.md) | The shield type's full Strength | The strength a shield of this type starts with. | Phobos |
| [`PassPercent`](../manual/content/keys/passpercent--shieldtype.md) | `0.0` | The share of a hit's damage before armor that reaches the object while the shield is up. | Phobos |
| [`Pips`](../manual/content/keys/pips--shieldtype.md) | The [AudioVisual] Pips.Shield frames, then frame 16 of pips.shp | The pips.shp frames of the strength bar of a shield on an object that is not a building, for green, yellow and red. | Phobos |
| [`Pips.Building`](../manual/content/keys/pips.building--shieldtype.md) | The [AudioVisual] Pips.Shield.Building frames, then frame 5 of pips.shp | The pips.shp frames of the strength pips of a shield on a structure, for green, yellow and red. | Phobos |
| [`Powered`](../manual/content/keys/powered--shieldtype.md) | `no` | Whether a structure stops working while its house is short of power, or whether a shield goes off line without power. | Phobos |
| [`ReceivedDamage.Maximum`](../manual/content/keys/receiveddamage.maximum--shieldtype.md) | `2147483647` | The most damage the shield takes from one hit. | Phobos |
| [`ReceivedDamage.Minimum`](../manual/content/keys/receiveddamage.minimum--shieldtype.md) | `-2147483648` | The least damage the shield takes from one hit. | Phobos |
| [`Respawn`](../manual/content/keys/respawn--shieldtype.md) | `0.0` | The strength a broken shield comes back with: a share of its Strength, or a number of points. | Phobos |
| [`Respawn.Anim`](../manual/content/keys/respawn.anim--shieldtype.md) | `none` | Animations, one picked at random, played when the shield comes back. | Phobos |
| [`Respawn.Rate`](../manual/content/keys/respawn.rate--shieldtype.md) | `0.0` | The game minutes a broken shield takes to come back. | Phobos |
| [`Respawn.RestartInCombat`](../manual/content/keys/respawn.restartincombat--shieldtype.md) | `yes` | With yes, a hit on the object starts a broken shield's wait to come back again. | Phobos |
| [`Respawn.RestartInCombatDelay`](../manual/content/keys/respawn.restartincombatdelay--shieldtype.md) | `0` | Frames after the last hit before a broken shield's wait to come back starts again. | Phobos |
| [`Respawn.Weapon`](../manual/content/keys/respawn.weapon--shieldtype.md) | `none` | A weapon set off at the object when its shield comes back. | Phobos |
| [`SelfHealing`](../manual/content/keys/selfhealing--shieldtype.md) | `0.0` | Whether an object heals itself, or the strength a shield regains each step. | Phobos |
| [`SelfHealing.EnabledBy`](../manual/content/keys/selfhealing.enabledby--shieldtype.md) | `none` | Structure types one of which the owner must have working for the shield to heal or come back. | Phobos |
| [`SelfHealing.Rate`](../manual/content/keys/selfhealing.rate--shieldtype.md) | `0.0` | The game minutes, of 900 frames each, between a shield's `SelfHealing` steps; 0 heals it at once. | Phobos |
| [`SelfHealing.RestartInCombat`](../manual/content/keys/selfhealing.restartincombat--shieldtype.md) | `yes` | With yes, a hit on the object starts the shield's next self-healing step's wait again. | Phobos |
| [`SelfHealing.RestartInCombatDelay`](../manual/content/keys/selfhealing.restartincombatdelay--shieldtype.md) | `0` | Frames after the last hit before the shield heals again. | Phobos |
| [`Strength`](../manual/content/keys/strength--shieldtype.md) | `0` | The maximum strength of most object types; wall overlays use it as a per-hit damage threshold. | Phobos |
| [`Tint.Color`](../manual/content/keys/tint.color--shieldtype.md) | no tint | The red, green and blue amounts added to the object’s colours while the shield is up. | Phobos |
| [`Tint.Intensity`](../manual/content/keys/tint.intensity--shieldtype.md) | `0` | The amount added to the object’s brightness while the shield is up. | Phobos |
| [`Tint.VisibleToHouses`](../manual/content/keys/tint.visibletohouses--shieldtype.md) | `all` | The houses, seen from the local player, whose objects show the tint. | Phobos |

### Side

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AdvancedPowerPlant`](../manual/content/keys/advancedpowerplant--side.md) | Computed; see the page | The BuildingType a computer house playing for this side inserts to cover a power shortfall, once the structures the house owns meet this type's `Prerequisite` list. | OpenTS |
| [`AI.BaseDefenseCounts`](../manual/content/keys/ai.basedefensecounts.md) | Computed; see the page | How many base defenses a computer house of this side plans, per difficulty slot, in place of the [General] count list. | Ares |
| [`AI.BaseDefenses`](../manual/content/keys/ai.basedefenses.md) | Computed; see the page | The base defenses a computer house of this side may build, in place of the [AI] list for the side's place in [Sides]. | Ares |
| [`AIBaseDefenseCoefficient`](../manual/content/keys/aibasedefensecoefficient--side.md) | Computed; see the page | Scales how many base defenses a computer house playing for this side mixes into its base plan as the plan grows more expensive. | OpenTS |
| [`AIBaseDefensePlaceholders`](../manual/content/keys/aibasedefenseplaceholders--side.md) | 3 for the first side and 2 for every other | Sets how many extra base defenses a computer house playing for this side adds at the end of its generated base plan. | OpenTS |
| [`AIBaseDefensesWithWalls`](../manual/content/keys/aibasedefenseswithwalls--side.md) | yes for the second side and no for every other | Whether a computer house playing for this side adds its `AIBaseDefensePlaceholders` block of extra base defenses even when it also plans a perimeter wall. | OpenTS |
| [`AIBuildsWalls`](../manual/content/keys/aibuildswalls--side.md) | Computed; see the page | Whether computer houses plan a perimeter wall around their bases. | OpenTS |
| [`AIWallDefense`](../manual/content/keys/aiwalldefense--side.md) | The first side takes GDIWallDefense as each rules file sets it; any other side uses 0 | Along its perimeter wall, a computer house playing for this side adds pairs of a wall tower and a base defense. | OpenTS |
| [`AIWallDefenseCoefficient`](../manual/content/keys/aiwalldefensecoefficient--side.md) | Computed; see the page | The part of the limit on wall tower and defense pairs that grows with the game's difficulty. | OpenTS |
| [`AIWallTowers`](../manual/content/keys/aiwalltowers--side.md) | The first side takes WallTower as each rules file sets it; every other side lists none | The wall towers a computer house playing for this side builds, each meant to carry a base defense that plugs into it. | OpenTS |
| [`BriefingTheme`](../manual/content/keys/briefingtheme--side.md) | `none` | The music of the briefing for this side. | Phobos |
| [`CampaignScore.Animation`](../manual/content/keys/campaignscore.animation.md) | Computed; see the page | The shape looped on the campaign score screen. | Ares |
| [`CampaignScore.Background`](../manual/content/keys/campaignscore.background.md) | Computed; see the page | The shape drawn as the background of the campaign score screen for a side. | Ares |
| [`CampaignScore.OverParTheme`](../manual/content/keys/campaignscore.overpartheme.md) | `SCORE` | The theme played behind the campaign score screen for a side when the mission was won in more than its par time. | Ares |
| [`CampaignScore.Palette`](../manual/content/keys/campaignscore.palette.md) | Computed; see the page | The palette of the campaign score screen for a side. | Ares |
| [`CampaignScore.Transition`](../manual/content/keys/campaignscore.transition.md) | Computed; see the page | The plate shape of the classic campaign score screen for a side. | Ares |
| [`CampaignScore.UnderParTheme`](../manual/content/keys/campaignscore.underpartheme.md) | `SCORE` | The theme played behind the campaign score screen for a side when the mission was won in no more than its par time. | Ares |
| [`Crew`](../manual/content/keys/crew.md) | Computed; see the page | The InfantryType that leaves a destroyed or sold crewed object owned by a house of the side. | Ares |
| [`DefaultDisguise`](../manual/content/keys/defaultdisguise.md) | Computed; see the page | The InfantryType that an object with PermaDisguise shows for a house of the side when it has no other disguise. | Ares |
| [`Engineer`](../manual/content/keys/engineer--side.md) | The `[General]` `Engineer` type | Whether a soldier restores and captures structures, or which InfantryType a destroyed or sold structure can hand back as an engineer. | Ares |
| [`EVA.Tag`](../manual/content/keys/eva.tag.md) | Computed; see the page | The announcer voice a side hears, named by one of the voices EVAMD.INI offers. | Ares |
| [`GraphicalText.Image`](../manual/content/keys/graphicaltext.image.md) | `GRFXTXT.SHP` | The shape whose frames are the banners shown when a mission or match is won or lost, for a side. | Ares |
| [`GraphicalText.Palette`](../manual/content/keys/graphicaltext.palette.md) | `GRFXTXT.PAL` | The palette file the won and lost banners of a side are drawn with. | Ares |
| [`Hud.Color`](../manual/content/keys/hud.color.md) | Computed; see the page | The color the modern in-game interface frames its panels and accents in for a side. | OpenYR |
| [`HunterSeeker`](../manual/content/keys/hunterseeker--side.md) | Computed; see the page | Marks a type as a hunter-seeker drone, or names the drone a side's hunter-seeker superweapon launches. | OpenTS |
| [`LoadingTheme`](../manual/content/keys/loadingtheme--side.md) | `none` | The value names a theme from the theme file. | Ares |
| [`MessageTextColor`](../manual/content/keys/messagetextcolor.md) | `none` | The color scheme of the text a map's text action prints for a player of the side. | Ares |
| [`MultiplayerScore.Background`](../manual/content/keys/multiplayerscore.background.md) | Computed; see the page | The shape drawn as the side's picture on the multiplayer score screen. | Ares |
| [`MultiplayerScore.Bars`](../manual/content/keys/multiplayerscore.bars.md) | Computed; see the page | The PCX files drawn behind the title, the headings and each player row of the multiplayer score screen. | Ares |
| [`MultiplayerScore.LoseTheme`](../manual/content/keys/multiplayerscore.losetheme.md) | `SCORE` | The theme played behind the multiplayer score screen when the local player lost. | Ares |
| [`MultiplayerScore.Palette`](../manual/content/keys/multiplayerscore.palette.md) | Computed; see the page | The palette the multiplayer score screen's picture is drawn with. | Ares |
| [`MultiplayerScore.WinTheme`](../manual/content/keys/multiplayerscore.wintheme.md) | `SCORE` | The theme played behind the multiplayer score screen when the local player won. | Ares |
| [`ParaDrop.Aircraft`](../manual/content/keys/paradrop.aircraft--side.md) | `PDPLANE` | Names the aircraft that carries paratroopers. | Ares |
| [`ParaDrop.Num`](../manual/content/keys/paradrop.num--side.md) | The side's `[General]` counts: `AllyParaDropNum`, `SovParaDropNum` or `YuriParaDropNum` | Gives the count of each paradrop type. | Ares |
| [`ParaDrop.Types`](../manual/content/keys/paradrop.types--side.md) | The side's `[General]` list: `AllyParaDropInf`, `SovParaDropInf` or `YuriParaDropInf` | Lists the types a paradrop drops. | Ares |
| [`PowerTurbine`](../manual/content/keys/powerturbine--side.md) | Computed; see the page | The power plant upgrade a computer house playing for this side prefers when it inserts a plant to cover a power shortfall. | OpenTS |
| [`RegularPowerPlant`](../manual/content/keys/regularpowerplant--side.md) | Computed; see the page | The BuildingType a computer house playing for this side inserts to cover a power shortfall when neither its `PowerTurbine` nor its `AdvancedPowerPlant` qualifies. | OpenTS |
| [`Sidebar.MixFileIndex`](../manual/content/keys/sidebar.mixfileindex.md) | Computed; see the page | The number that names the sidebar archives a side plays with. | Ares |
| [`Sidebar.YuriFileNames`](../manual/content/keys/sidebar.yurifilenames.md) | Yes for the third side in `[Sides]` and no for every other side | Whether the side's radar logo is drawn from RADARY.SHP in the colors of RADARYURI.PAL. | Ares |
| [`SuperWeaponSidebar.BottomPCX`](../manual/content/keys/superweaponsidebar.bottompcx.md) | (none) | The picture drawn below the last cameo of each superweapon sidebar column. | Phobos |
| [`SuperWeaponSidebar.CenterPCX`](../manual/content/keys/superweaponsidebar.centerpcx.md) | (none) | The picture drawn behind each row of each superweapon sidebar column. | Phobos |
| [`SuperWeaponSidebar.OffPCX`](../manual/content/keys/superweaponsidebar.offpcx.md) | (none) | The picture of the superweapon sidebar's toggle button while the cameos are hidden. | Phobos |
| [`SuperWeaponSidebar.OnPCX`](../manual/content/keys/superweaponsidebar.onpcx.md) | (none) | The picture of the superweapon sidebar's toggle button while the cameos are shown. | Phobos |
| [`SuperWeaponSidebar.TopPCX`](../manual/content/keys/superweaponsidebar.toppcx.md) | (none) | The picture drawn above the first cameo of each superweapon sidebar column. | Phobos |
| [`SurvivorDivisor`](../manual/content/keys/survivordivisor.md) | Computed; see the page | The credits of a crewed structure's refund that make one survivor, for a house of the side. | Ares |
| [`Technician`](../manual/content/keys/technician--side.md) | The `[General]` `Technician` type | The InfantryType that a crewed object leaves as a technician survivor. | Ares |
| [`ToolTipColor`](../manual/content/keys/tooltipcolor.md) | `none` | The color of the border and text of the classic sidebar's tooltips for a side. | Ares |

### SuperWeaponType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Battery.KeepOnline`](../manual/content/keys/battery.keeponline--superweapontype.md) | `none` | Lists the structures a running battery keeps powered on. | Ares |
| [`Battery.Overpower`](../manual/content/keys/battery.overpower--superweapontype.md) | `none` | Lists the structures a running battery overpowers. | Ares |
| [`Battery.Power`](../manual/content/keys/battery.power--superweapontype.md) | `0` | Sets the power a running battery adds. | Ares |
| [`CameoPriority`](../manual/content/keys/cameopriority--superweapontype.md) | `0` | A greater value puts this superweapon's cameo ahead of the others on its strip, before every other ordering rule. | Phobos |
| [`CameoSortOrder`](../manual/content/keys/cameosortorder--superweapontype.md) | `0` | Orders a type's sidebar cameo among the cameos of the same kind. | OpenTS |
| [`Chronosphere.AffectsIronCurtain`](../manual/content/keys/chronosphere.affectsironcurtain--superweapontype.md) | `no` | Chooses whether a chronoshift moves units under the Iron Curtain. | Ares |
| [`Chronosphere.AffectsUndeployable`](../manual/content/keys/chronosphere.affectsundeployable--superweapontype.md) | `no` | Makes the chronosphere move every structure that can undeploy, as if it were a vehicle. | Ares |
| [`Chronosphere.AffectsUnwarpable`](../manual/content/keys/chronosphere.affectsunwarpable--superweapontype.md) | `yes` | Chooses whether a chronoshift moves units that cannot be warped. | Ares |
| [`Chronosphere.BlastDest`](../manual/content/keys/chronosphere.blastdest--superweapontype.md) | [General] ChronoBlastDest | Names the animation that plays over the target cell when units are chronoshifted. | Ares |
| [`Chronosphere.BlastSrc`](../manual/content/keys/chronosphere.blastsrc--superweapontype.md) | [General] ChronoBlast | Names the animation that plays over the picked cell when units are chronoshifted. | Ares |
| [`Chronosphere.BlowUnplaceable`](../manual/content/keys/chronosphere.blowunplaceable--superweapontype.md) | `yes` | Chooses whether a structure that cannot land at the target is destroyed or stays where it was. | Ares |
| [`Chronosphere.KillCargo`](../manual/content/keys/chronosphere.killcargo--superweapontype.md) | `no` | Chooses whether a chronoshift destroys the passengers of the units it moves. | Ares |
| [`Chronosphere.KillOrganic`](../manual/content/keys/chronosphere.killorganic--superweapontype.md) | `yes` | Chooses whether a chronoshift destroys organic units. | Ares |
| [`Chronosphere.KillTeleporters`](../manual/content/keys/chronosphere.killteleporters--superweapontype.md) | `no` | Chooses whether a chronoshift destroys units that can teleport. | Ares |
| [`Chronosphere.ReconsiderBuildings`](../manual/content/keys/chronosphere.reconsiderbuildings--superweapontype.md) | `yes` | Chooses whether a structure flagged as a deployed vehicle counts as a vehicle for the chronosphere. | Ares |
| [`Convert.AffectedHouses`](../manual/content/keys/convert.affectedhouses.md) | `owner` | The former name of Convert.AffectsHouse. | Phobos |
| [`Convert.AffectsHouse`](../manual/content/keys/convert.affectshouse.md) | `owner` | The houses whose units this superweapon converts. | Phobos |
| [`Convert.From`](../manual/content/keys/convert.from.md) | every type that can become Convert.To | Lists the types of units that this superweapon converts. | Phobos |
| [`Convert.To`](../manual/content/keys/convert.to.md) | nothing is converted | The type that this superweapon turns units on the map into. | Phobos |
| [`Cursor`](../manual/content/keys/cursor--superweapontype.md) | the cursor for the Action | Names the cursor shown over cells where the weapon may be aimed. | Ares |
| [`Deliver.BaseNormal`](../manual/content/keys/deliver.basenormal--superweapontype.md) | `yes` | Reads whether delivered structures count as part of the base; it has no effect yet. | Ares |
| [`Deliver.Buildups`](../manual/content/keys/deliver.buildups--superweapontype.md) | `yes` | Whether delivered structures play their construction animation. | Ares |
| [`Deliver.Owner`](../manual/content/keys/deliver.owner--superweapontype.md) | Invoker | Chooses who owns the objects a unit delivery brings in. | Ares |
| [`Deliver.Types`](../manual/content/keys/deliver.types--superweapontype.md) | `none` | Lists the objects a unit delivery brings in. | Ares |
| [`Detonate.AtFirer`](../manual/content/keys/detonate.atfirer.md) | no, so it happens at the target cell | Whether the detonation happens at the structure that fires the superweapon. | Phobos |
| [`Detonate.Damage`](../manual/content/keys/detonate.damage.md) | the damage of the weapon; `SW.Damage` for a warhead | The damage of Detonate.Warhead or Detonate.Weapon. | Phobos |
| [`Detonate.Warhead`](../manual/content/keys/detonate.warhead.md) | no warhead goes off | The warhead that goes off at the target cell when this superweapon fires. | Phobos |
| [`Detonate.Warhead.Full`](../manual/content/keys/detonate.warhead.full.md) | `yes` | Whether the detonation has all effects of its warhead instead of its damage alone. | Phobos |
| [`Detonate.Weapon`](../manual/content/keys/detonate.weapon.md) | no weapon goes off | The weapon whose shot goes off at the target cell when this superweapon fires. | Phobos |
| [`Dominator.Capture`](../manual/content/keys/dominator.capture--superweapontype.md) | `yes` | Chooses whether a psychic dominator takes units over. | Ares |
| [`Dominator.CaptureImmuneToPsionics`](../manual/content/keys/dominator.captureimmunetopsionics--superweapontype.md) | `no` | Chooses whether a psychic dominator takes over units that are immune to psionics. | Ares |
| [`Dominator.CaptureMindControlled`](../manual/content/keys/dominator.capturemindcontrolled--superweapontype.md) | `yes` | Chooses whether a psychic dominator takes over units that are mind controlled. | Ares |
| [`Dominator.CapturePermaMindControlled`](../manual/content/keys/dominator.capturepermamindcontrolled--superweapontype.md) | `yes` | Chooses whether a psychic dominator takes over units that are permanently mind controlled. | Ares |
| [`Dominator.ControlAnim`](../manual/content/keys/dominator.controlanim--superweapontype.md) | [CombatDamage] PermaControlledAnimationType | Names the animation shown over a unit a psychic dominator takes over. | Ares |
| [`Dominator.FireAtPercentage`](../manual/content/keys/dominator.fireatpercentage--superweapontype.md) | [General] DominatorFireAtPercentage | Sets how far through its first animation a psychic dominator fires. | Ares |
| [`Dominator.FirstAnim`](../manual/content/keys/dominator.firstanim--superweapontype.md) | [General] DominatorFirstAnim | Names the animation that plays over a psychic dominator's target before it fires. | Ares |
| [`Dominator.FirstAnimHeight`](../manual/content/keys/dominator.firstanimheight--superweapontype.md) | `0` | Sets how high above the ground the first dominator animation plays. | Ares |
| [`Dominator.PermanentCapture`](../manual/content/keys/dominator.permanentcapture--superweapontype.md) | `yes` | Chooses whether a unit a psychic dominator takes over is held for good. | Ares |
| [`Dominator.Ripple`](../manual/content/keys/dominator.ripple--superweapontype.md) | `yes` | Chooses whether a psychic dominator sends out its shockwave. | Ares |
| [`Dominator.SecondAnim`](../manual/content/keys/dominator.secondanim--superweapontype.md) | [General] DominatorSecondAnim | Names the animation that plays when a psychic dominator fires. | Ares |
| [`Dominator.SecondAnimHeight`](../manual/content/keys/dominator.secondanimheight--superweapontype.md) | `0` | Sets how high above the ground the second dominator animation plays. | Ares |
| [`DropPod.Maximum`](../manual/content/keys/droppod.maximum--superweapontype.md) | [General] DropPodInfantryMaximum | Sets the most pods a drop pod weapon lands. | Ares |
| [`DropPod.Minimum`](../manual/content/keys/droppod.minimum--superweapontype.md) | [General] DropPodInfantryMinimum | Sets the fewest pods a drop pod weapon lands. | Ares |
| [`DropPod.Types`](../manual/content/keys/droppod.types--superweapontype.md) | E1 and E2, equally likely | Lists the infantry a drop pod weapon lands. | Ares |
| [`DropPod.Veterancy`](../manual/content/keys/droppod.veterancy--superweapontype.md) | `2.0` | Sets the rank the pod infantry land with. | Ares |
| [`EMPulse.Cannons`](../manual/content/keys/empulse.cannons--superweapontype.md) | Computed; see the page | Lists the structures that fire this EM pulse. | Ares |
| [`EMPulse.Linked`](../manual/content/keys/empulse.linked--superweapontype.md) | `no` | Reads a flag for EM pulse cannons; it has no effect yet. | Ares |
| [`EMPulse.PulseBall`](../manual/content/keys/empulse.pulseball--superweapontype.md) | `PULSBALL` | Names the animation a cannon plays before it fires. | Ares |
| [`EMPulse.PulseDelay`](../manual/content/keys/empulse.pulsedelay--superweapontype.md) | `32` | Sets how many frames a cannon waits before it fires. | Ares |
| [`EMPulse.SuspendOthers`](../manual/content/keys/empulse.suspendothers.md) | `no` | Whether the other superweapons that fire the same cannons wait until this one has fired. | Phobos |
| [`EMPulse.TargetSelf`](../manual/content/keys/empulse.targetself--superweapontype.md) | `no` | Makes each firing cannon detonate its weapon on itself. | Ares |
| [`EMPulse.WeaponIndex`](../manual/content/keys/empulse.weaponindex.md) | 0, the primary weapon | The weapon slot that the EMPulse cannon fires for this superweapon. | Phobos |
| [`EVA.Activated`](../manual/content/keys/eva.activated--superweapontype.md) | The behavior's own line | Names the announcer line played when the weapon fires. | Ares |
| [`EVA.Activated.Allies`](../manual/content/keys/eva.activated.allies.md) | no line of its own | The EVA line allies of the firing player hear when this superweapon fires. | Phobos |
| [`EVA.Activated.Enemies`](../manual/content/keys/eva.activated.enemies.md) | no line of its own | The EVA line all other players hear when this superweapon fires. | Phobos |
| [`EVA.Activated.Owner`](../manual/content/keys/eva.activated.owner.md) | no line of its own | The EVA line the firing player hears when this superweapon fires. | Phobos |
| [`EVA.Detected`](../manual/content/keys/eva.detected--superweapontype.md) | The behavior's own line | Names the announcer line played when an enemy builds the structure that grants the weapon. | Ares |
| [`EVA.Impatient`](../manual/content/keys/eva.impatient--superweapontype.md) | `ImpatientVoice` | Names the announcer line played when the cameo is clicked before the weapon is ready. | Ares |
| [`EVA.InsufficientFunds`](../manual/content/keys/eva.insufficientfunds--superweapontype.md) | `EVA_InsufficientFunds` | Names the announcer line played when a shot is refused for lack of money. | Ares |
| [`EVA.LinkedSWAcquired`](../manual/content/keys/eva.linkedswacquired.md) | no line | The EVA line its player hears when SW.Link grants a weapon. | Phobos |
| [`EVA.Ready`](../manual/content/keys/eva.ready--superweapontype.md) | The behavior's own line | Names the announcer line played when the weapon is charged. | Ares |
| [`EVA.SelectTarget`](../manual/content/keys/eva.selecttarget--superweapontype.md) | The select-target line | Names the announcer line played when the cameo starts aiming. | Ares |
| [`HunterSeeker.Buildings`](../manual/content/keys/hunterseeker.buildings--superweapontype.md) | [SpecialWeapons] HSBuilding | Lists the structures that launch a hunter seeker. | Ares |
| [`HunterSeeker.RandomOnly`](../manual/content/keys/hunterseeker.randomonly--superweapontype.md) | `no` | Reads a targeting flag for hunter seekers; it has no effect yet. | Ares |
| [`HunterSeeker.Type`](../manual/content/keys/hunterseeker.type--superweapontype.md) | The side's HunterSeeker | Names the vehicle a hunter seeker launch sends out. | Ares |
| [`Light.Ambient`](../manual/content/keys/light.ambient--superweapontype.md) | The scenario's IonAmbient (storm), DominatorAmbient (dominator); 200 (missile) | Sets the ambient light of the lighting a nuclear missile, lightning storm or psychic dominator gives the map. | Ares |
| [`Light.Blue`](../manual/content/keys/light.blue--superweapontype.md) | The scenario's IonBlue or DominatorBlue (storm, dominator); 125 (missile) | Sets the blue tint of the lighting a nuclear missile, lightning storm or psychic dominator gives the map. | Ares |
| [`Light.Enabled`](../manual/content/keys/light.enabled--superweapontype.md) | `yes` | Chooses whether a nuclear missile, lightning storm or psychic dominator lights the map. | Ares |
| [`Light.Green`](../manual/content/keys/light.green--superweapontype.md) | The scenario's IonGreen or DominatorGreen (storm, dominator); 150 (missile) | Sets the green tint of the lighting a nuclear missile, lightning storm or psychic dominator gives the map. | Ares |
| [`Light.Red`](../manual/content/keys/light.red--superweapontype.md) | The scenario's IonRed or DominatorRed (storm, dominator); 175 (missile) | Sets the red tint of the lighting a nuclear missile, lightning storm or psychic dominator gives the map. | Ares |
| [`Lightning.BoltExplosion`](../manual/content/keys/lightning.boltexplosion--superweapontype.md) | The explosion that the bolt's damage and warhead pick | Names the animation each lightning bolt leaves where it strikes. | Ares |
| [`Lightning.Bolts`](../manual/content/keys/lightning.bolts--superweapontype.md) | [General] WeatherConBolts | Lists the bolt animations a lightning storm can use. | Ares |
| [`Lightning.CloudHeight`](../manual/content/keys/lightning.cloudheight--superweapontype.md) | `-1` | Sets the height of a lightning storm's clouds above the ground. | Ares |
| [`Lightning.Clouds`](../manual/content/keys/lightning.clouds--superweapontype.md) | [General] WeatherConClouds | Lists the cloud animations a lightning storm can use. | Ares |
| [`Lightning.Debris`](../manual/content/keys/lightning.debris--superweapontype.md) | [AudioVisual] MetallicDebris | Lists the debris animations a lightning bolt can throw up. | Ares |
| [`Lightning.DebrisMax`](../manual/content/keys/lightning.debrismax--superweapontype.md) | `4` | Sets the most debris a lightning bolt throws up. | Ares |
| [`Lightning.DebrisMin`](../manual/content/keys/lightning.debrismin--superweapontype.md) | `2` | Sets the least debris a lightning bolt throws up. | Ares |
| [`Lightning.Duration`](../manual/content/keys/lightning.duration--superweapontype.md) | [General] LightningStormDuration | Sets how many frames a lightning storm rages. | Ares |
| [`Lightning.HitDelay`](../manual/content/keys/lightning.hitdelay--superweapontype.md) | [General] LightningHitDelay | Sets how often a cloud gathers over the center of a lightning storm. | Ares |
| [`Lightning.IgnoreLightningRod`](../manual/content/keys/lightning.ignorelightningrod--superweapontype.md) | `no` | Stops a lightning storm from favoring structures with LightningRod=yes. | Ares |
| [`Lightning.PrintText`](../manual/content/keys/lightning.printtext--superweapontype.md) | [General] LightningPrintText | Chooses whether a lightning storm warns the players. | Ares |
| [`Lightning.RadarOutage`](../manual/content/keys/lightning.radaroutage--superweapontype.md) | [General] LightningStormDuration | Sets how many frames a lightning storm jams radar. | Ares |
| [`Lightning.RadarOutageAffects`](../manual/content/keys/lightning.radaroutageaffects--superweapontype.md) | `enemies` | Chooses which houses a lightning storm jams radar for. | Ares |
| [`Lightning.ScatterCount`](../manual/content/keys/lightning.scattercount--superweapontype.md) | `1` | Sets how many clouds gather around a lightning storm each time. | Ares |
| [`Lightning.ScatterDelay`](../manual/content/keys/lightning.scatterdelay--superweapontype.md) | [General] LightningScatterDelay | Sets how often clouds gather around the center of a lightning storm. | Ares |
| [`Lightning.Separation`](../manual/content/keys/lightning.separation--superweapontype.md) | [General] LightningSeparation | Sets how far apart the random clouds of a lightning storm must be. | Ares |
| [`Lightning.Sounds`](../manual/content/keys/lightning.sounds--superweapontype.md) | [AudioVisual] LightningSounds | Lists the sounds a lightning bolt can play. | Ares |
| [`LimboDelivery.IDs`](../manual/content/keys/limbodelivery.ids.md) | the structures have no number and cannot be removed | The numbers under which LimboKill.IDs finds the structures of LimboDelivery.Types, in the same order. | Phobos |
| [`LimboDelivery.RandomWeights`](../manual/content/keys/limbodelivery.randomweights.md) | every listed structure is delivered | The weight of each structure of LimboDelivery.Types when a roll picks one. | Phobos |
| [`LimboDelivery.RollChances`](../manual/content/keys/limbodelivery.rollchances.md) | every roll happens | The chance of each roll that picks a structure from LimboDelivery.Types, such as `50%`. | Phobos |
| [`LimboDelivery.Types`](../manual/content/keys/limbodelivery.types.md) | nothing is delivered | Lists the structures this superweapon gives the firing house without placing them on the map. | Phobos |
| [`LimboKill.Affected`](../manual/content/keys/limbokill.affected.md) | `owner` | The former name of LimboKill.AffectsHouse. | Phobos |
| [`LimboKill.AffectsHouse`](../manual/content/keys/limbokill.affectshouse.md) | `owner` | The houses that lose structures to LimboKill.IDs. | Phobos |
| [`LimboKill.Counts`](../manual/content/keys/limbokill.counts.md) | all of them | How many structures of each number in LimboKill.IDs are removed, in the same order. | Phobos |
| [`LimboKill.IDs`](../manual/content/keys/limbokill.ids.md) | nothing is removed | Lists the numbers of the delivered structures that this superweapon removes. | Phobos |
| [`Message.Abort`](../manual/content/keys/message.abort--superweapontype.md) | The stock refusal message | Replaces the refusal message of a lightning storm or psychic dominator. | Ares |
| [`Message.Activate`](../manual/content/keys/message.activate--superweapontype.md) | `none` | Prints a message to every player when the effect starts. | Ares |
| [`Message.Activated.Allies`](../manual/content/keys/message.activated.allies.md) | no message | The CSF label of the message allies of the firing player see when this superweapon fires. | Phobos |
| [`Message.Activated.Enemies`](../manual/content/keys/message.activated.enemies.md) | no message | The CSF label of the message all other players see when this superweapon fires. | Phobos |
| [`Message.Activated.Owner`](../manual/content/keys/message.activated.owner.md) | no message | The CSF label of the message the firing player sees when this superweapon fires. | Phobos |
| [`Message.CannotFire`](../manual/content/keys/message.cannotfire--superweapontype.md) | `MSG:CannotFire` | Names the message shown when cameo-click targeting finds no target. | Ares |
| [`Message.Color`](../manual/content/keys/message.color--superweapontype.md) | The local player's color | Prints the weapon's messages in a named color scheme. | Ares |
| [`Message.Detected`](../manual/content/keys/message.detected--superweapontype.md) | `none` | Prints a message when an enemy builds the structure that grants the weapon. | Ares |
| [`Message.FirerColor`](../manual/content/keys/message.firercolor--superweapontype.md) | `no` | Prints the weapon's messages in the firing house's color. | Ares |
| [`Message.InsufficientFunds`](../manual/content/keys/message.insufficientfunds--superweapontype.md) | `none` | Prints a message when a shot is refused for lack of money. | Ares |
| [`Message.Launch`](../manual/content/keys/message.launch--superweapontype.md) | `none` | Prints a message to every player when the weapon fires. | Ares |
| [`Message.LinkedSWAcquired`](../manual/content/keys/message.linkedswacquired.md) | no message | The CSF label of the message its player sees when SW.Link grants a weapon. | Phobos |
| [`Message.Ready`](../manual/content/keys/message.ready--superweapontype.md) | `none` | Prints a message to the owner when the weapon is charged. | Ares |
| [`Money.Amount`](../manual/content/keys/money.amount--superweapontype.md) | `0` | Charges or pays the house each time the weapon fires. | Ares |
| [`Mutate.Explosion`](../manual/content/keys/mutate.explosion--superweapontype.md) | The rules' MutateExplosion | Chooses for one genetic mutator whether it strikes as a blast or mutates the infantry in an area. | Ares |
| [`Mutate.IgnoreCyborg`](../manual/content/keys/mutate.ignorecyborg--superweapontype.md) | `no` | Spares infantry with Cyborg=yes from a genetic mutator that works on an area. | Ares |
| [`Mutate.IgnoreNotHuman`](../manual/content/keys/mutate.ignorenothuman--superweapontype.md) | `no` | Spares infantry with NotHuman=yes from a genetic mutator that works on an area. | Ares |
| [`Mutate.KillNatural`](../manual/content/keys/mutate.killnatural--superweapontype.md) | `yes` | Kills infantry with Natural=yes outright when a genetic mutator deals damage through its warhead. | Ares |
| [`NoCursor`](../manual/content/keys/nocursor--superweapontype.md) | `Disallowed` | Names the cursor shown over cells where the weapon may not be aimed. | Ares |
| [`Nuke.Payload`](../manual/content/keys/nuke.payload--superweapontype.md) | The `NukePayload` weapon | Names the weapon a missile weapon drops on its target. | Ares |
| [`Nuke.PsiWarning`](../manual/content/keys/nuke.psiwarning--superweapontype.md) | The PSIWARN animation, when the rules load it | The animation that marks the target of this super weapon's missile, in place of PSIWARN. | Ares |
| [`Nuke.SiloLaunch`](../manual/content/keys/nuke.silolaunch--superweapontype.md) | `yes` | Chooses whether a silo launches the missile. | Ares |
| [`Nuke.TakeOff`](../manual/content/keys/nuke.takeoff--superweapontype.md) | [General] NukeTakeOff | The animation a missile silo plays as this super weapon's missile takes off. | Ares |
| [`ParaDrop.Aircraft`](../manual/content/keys/paradrop.aircraft--superweapontype.md) | `PDPLANE` | Names the aircraft that carries the paratroopers. | Ares |
| [`ParaDrop.Count`](../manual/content/keys/paradrop.count--superweapontype.md) | `1` | Sets how many planes a paradrop weapon sends. | Ares |
| [`ParaDrop.Num`](../manual/content/keys/paradrop.num--superweapontype.md) | The side's paradrop lists | Lists how many of each type a paradrop plane carries. | Ares |
| [`ParaDrop.Types`](../manual/content/keys/paradrop.types--superweapontype.md) | The side's paradrop lists | Lists the infantry and vehicles a paradrop weapon carries. | Ares |
| [`Protect.Duration`](../manual/content/keys/protect.duration--superweapontype.md) | [CombatDamage] IronCurtainDuration; [General] ForceShieldDuration | Sets how many frames an iron curtain or force shield protects. | Ares |
| [`Protect.PlayFadeSoundTime`](../manual/content/keys/protect.playfadesoundtime--superweapontype.md) | [General] ForceShieldPlayFadeSoundTime | Sets how many frames before a force shield ends its `SpecialSound=` plays. | Ares |
| [`Protect.PowerOutage`](../manual/content/keys/protect.poweroutage--superweapontype.md) | [General] ForceShieldBlackoutDuration | Sets how many frames a force shield shuts off its house's power. | Ares |
| [`SidebarPalette`](../manual/content/keys/sidebarpalette.md) | `CAMEO.PAL` | The palette file a superweapon's sidebar cameo is drawn with. | Ares |
| [`SidebarPCX`](../manual/content/keys/sidebarpcx.md) | (none) | The PCX picture drawn as a superweapon's sidebar cameo instead of its `SidebarImage=` shape. | Ares |
| [`SonarPulse.Delay`](../manual/content/keys/sonarpulse.delay--superweapontype.md) | `60` | Sets how long a sonar pulse keeps decloaked objects visible. | Ares |
| [`SpyPlane.Count`](../manual/content/keys/spyplane.count--superweapontype.md) | `1` | Sets how many aircraft a spy plane weapon sends. | Ares |
| [`SpyPlane.Mission`](../manual/content/keys/spyplane.mission--superweapontype.md) | Spyplane Approach, the stock photographing flight | The mission the planes of a spy plane weapon fly. | Ares |
| [`SpyPlane.Type`](../manual/content/keys/spyplane.type--superweapontype.md) | SPYP, one for each AllyParaDropInf entry | Names the aircraft a spy plane weapon sends. | Ares |
| [`SuperWeaponSidebar.Allow`](../manual/content/keys/superweaponsidebar.allow.md) | Computed; see the page | Whether this superweapon is listed in the superweapon sidebar. | Phobos |
| [`SuperWeaponSidebar.PriorityHouses`](../manual/content/keys/superweaponsidebar.priorityhouses.md) | (none) | The countries for which this superweapon is listed before the others in the superweapon sidebar. | Phobos |
| [`SuperWeaponSidebar.RequiredHouses`](../manual/content/keys/superweaponsidebar.requiredhouses.md) | (none) | The countries for which this superweapon may be listed in the superweapon sidebar. | Phobos |
| [`SW.ActivationSound`](../manual/content/keys/sw.activationsound--superweapontype.md) | `none` | Plays a second sound at the target cell when the effect starts. | Ares |
| [`SW.AffectsHouse`](../manual/content/keys/sw.affectshouse--superweapontype.md) | All houses; enemies for a sonar pulse | Chooses whose objects an iron curtain, chronosphere, genetic mutator, psychic dominator, force shield or sonar pulse affects. | Ares |
| [`SW.AffectsTarget`](../manual/content/keys/sw.affectstarget--superweapontype.md) | Computed; see the page | Chooses which cells and objects an iron curtain, chronosphere, genetic mutator, psychic dominator or sonar pulse affects. | Ares |
| [`SW.AIRequiresHouse`](../manual/content/keys/sw.airequireshouse--superweapontype.md) | No limit | Limits the cells the computer may aim this superweapon at by who owns their contents. | Ares |
| [`SW.AIRequiresTarget`](../manual/content/keys/sw.airequirestarget--superweapontype.md) | No limit | Limits the cells the computer may aim this superweapon at by their contents. | Ares |
| [`SW.AITargeting`](../manual/content/keys/sw.aitargeting--superweapontype.md) | Each behavior has its own rule | Chooses how the computer, automatic fire and cameo-click targeting pick a target. | Ares |
| [`SW.AITargeting.Constraints`](../manual/content/keys/sw.aitargeting.constraints--superweapontype.md) | `none` | Names conditions that must hold before the computer fires this superweapon. | Ares |
| [`SW.AITargeting.Preference`](../manual/content/keys/sw.aitargeting.preference--superweapontype.md) | Computed; see the page | Makes the computer aim this superweapon at the offensive or defensive cell a trigger set, in place of its own pick. | Ares |
| [`SW.AllowAI`](../manual/content/keys/sw.allowai--superweapontype.md) | `yes` | Whether a house the computer controls may hold this superweapon. | Ares |
| [`SW.AllowPlayer`](../manual/content/keys/sw.allowplayer--superweapontype.md) | `yes` | Whether a house a person controls may hold this superweapon. | Ares |
| [`SW.AlwaysGranted`](../manual/content/keys/sw.alwaysgranted--superweapontype.md) | `no` | Gives every house the weapon without a structure. | Ares |
| [`SW.Animation`](../manual/content/keys/sw.animation--superweapontype.md) | `none` | Plays an animation on the target cell when the effect starts. | Ares |
| [`SW.AnimationHeight`](../manual/content/keys/sw.animationheight--superweapontype.md) | `5` | Sets how high above the ground `SW.Animation=` plays. | Ares |
| [`SW.AnyDesignator`](../manual/content/keys/sw.anydesignator--superweapontype.md) | `no` | Accepts any of the player's objects as a designator. | Ares |
| [`SW.AnyInhibitor`](../manual/content/keys/sw.anyinhibitor--superweapontype.md) | `no` | Lets any enemy object inhibit this superweapon. | Ares |
| [`SW.AutoFire`](../manual/content/keys/sw.autofire--superweapontype.md) | `no` | Fires the weapon as soon as it is ready, at the cell the computer's rules pick. | Ares |
| [`SW.AuxBuildings`](../manual/content/keys/sw.auxbuildings--superweapontype.md) | `none` | Holds this superweapon only while the house owns one of the listed structures. | Ares |
| [`SW.AuxTechnos`](../manual/content/keys/sw.auxtechnos.md) | no object is needed | Lists the object types of which a house must own one to have this superweapon. | Phobos |
| [`SW.ChargeToDrainRatio`](../manual/content/keys/sw.chargetodrainratio--superweapontype.md) | [General] ChargeToDrainRatio | Sets how long a charge-draining weapon runs compared with its charge time. | Ares |
| [`SW.CreateRadarEvent`](../manual/content/keys/sw.createradarevent--superweapontype.md) | `no` | Flashes a superweapon event on every player's radar at the target. | Ares |
| [`SW.Damage`](../manual/content/keys/sw.damage--superweapontype.md) | `-1` | Sets the damage a generic warhead, missile strike, lightning bolt or dominator blast deals. | Ares |
| [`SW.Deferment`](../manual/content/keys/sw.deferment--superweapontype.md) | 0, or 20 for UnitDelivery | Delays the weapon's effect after the shot. | Ares |
| [`SW.Designators`](../manual/content/keys/sw.designators--superweapontype.md) | `none` | Requires one of the player's objects of the listed types near the target. | Ares |
| [`SW.FireIntoShroud`](../manual/content/keys/sw.fireintoshroud--superweapontype.md) | `yes` | Whether the weapon may be aimed at unexplored shroud. | Ares |
| [`SW.ForbiddenHouses`](../manual/content/keys/sw.forbiddenhouses--superweapontype.md) | No country | Withholds this superweapon from the listed countries. | Ares |
| [`SW.Group`](../manual/content/keys/sw.group--superweapontype.md) | `0` | Gives the weapon a group number that the Iron Curtain me team script line matches. | Ares |
| [`SW.Inhibitors`](../manual/content/keys/sw.inhibitors--superweapontype.md) | `none` | Blocks this superweapon near enemy objects of the listed types. | Ares |
| [`SW.InitialReady`](../manual/content/keys/sw.initialready--superweapontype.md) | `no` | Makes the weapon fully charged the first time the house holds it. | Ares |
| [`SW.Link`](../manual/content/keys/sw.link.md) | no weapon is linked | Lists the superweapons that this one grants, charges or resets for the firing house. | Phobos |
| [`SW.Link.Grant`](../manual/content/keys/sw.link.grant.md) | `no` | Whether the house receives the weapons of SW.Link that it does not have. | Phobos |
| [`SW.Link.RandomWeights`](../manual/content/keys/sw.link.randomweights.md) | every listed weapon is used | The weight of each superweapon of SW.Link when a roll picks one. | Phobos |
| [`SW.Link.Ready`](../manual/content/keys/sw.link.ready.md) | `no` | Whether the weapons of SW.Link are charged at once. | Phobos |
| [`SW.Link.Reset`](../manual/content/keys/sw.link.reset.md) | `no` | Whether the weapons of SW.Link start to charge anew. | Phobos |
| [`SW.Link.RollChances`](../manual/content/keys/sw.link.rollchances.md) | every roll happens | The chance of each roll that picks a weapon from SW.Link, such as `50%`. | Phobos |
| [`SW.ManualFire`](../manual/content/keys/sw.manualfire--superweapontype.md) | `yes` | Whether clicking the cameo fires or aims the weapon. | Ares |
| [`SW.MaxCount`](../manual/content/keys/sw.maxcount--superweapontype.md) | `1` | Sets how many launch structures a hunter seeker or EM pulse shot uses. | Ares |
| [`SW.NegBuildings`](../manual/content/keys/sw.negbuildings--superweapontype.md) | `none` | Withdraws this superweapon while the house owns any of the listed structures. | Ares |
| [`SW.NegTechnos`](../manual/content/keys/sw.negtechnos.md) | no object takes it away | Lists the object types that take this superweapon away from a house that owns one. | Phobos |
| [`SW.Next`](../manual/content/keys/sw.next.md) | no other weapon fires | Lists the superweapons that fire at the same cell after this one. | Phobos |
| [`SW.Next.IgnoreDesignators`](../manual/content/keys/sw.next.ignoredesignators.md) | `yes` | Whether the weapons of SW.Next fire at a cell outside the range of their designators. | Phobos |
| [`SW.Next.IgnoreInhibitors`](../manual/content/keys/sw.next.ignoreinhibitors.md) | `no` | Whether the weapons of SW.Next fire at a cell that an inhibitor covers. | Phobos |
| [`SW.Next.RandomWeights`](../manual/content/keys/sw.next.randomweights.md) | every listed weapon fires | The weight of each superweapon of SW.Next when a roll picks one. | Phobos |
| [`SW.Next.RealLaunch`](../manual/content/keys/sw.next.reallaunch.md) | `yes` | Whether the house must own the weapons of SW.Next and have them charged. | Phobos |
| [`SW.Next.RollChances`](../manual/content/keys/sw.next.rollchances.md) | every roll happens | The chance of each roll that picks a weapon from SW.Next, such as `50%`. | Phobos |
| [`SW.PostDependent`](../manual/content/keys/sw.postdependent--superweapontype.md) | the first PostClick=yes weapon whose PreDependent= names ChronoSphere | Names the weapon whose second click completes a chronosphere shot. | Ares |
| [`SW.Range`](../manual/content/keys/sw.range--superweapontype.md) | Computed; see the page | Sets the area an iron curtain, chronosphere, genetic mutator, psychic dominator, psychic reveal, sonar pulse or lightning storm covers. | Ares |
| [`SW.RangeMaximum`](../manual/content/keys/sw.rangemaximum--superweapontype.md) | No limit | Sets how far from its launch structure this superweapon may be aimed. | Ares |
| [`SW.RangeMinimum`](../manual/content/keys/sw.rangeminimum--superweapontype.md) | No limit | Sets how close to its launch structure this superweapon may be aimed. | Ares |
| [`SW.RequiredHouses`](../manual/content/keys/sw.requiredhouses--superweapontype.md) | All countries | Limits this superweapon to the listed countries. | Ares |
| [`SW.RequiresHouse`](../manual/content/keys/sw.requireshouse--superweapontype.md) | No limit | Limits where this superweapon may be aimed by who owns the object on the cell. | Ares |
| [`SW.RequiresTarget`](../manual/content/keys/sw.requirestarget--superweapontype.md) | No limit | Limits where this superweapon may be aimed by what is on the cell. | Ares |
| [`SW.Shots`](../manual/content/keys/sw.shots--superweapontype.md) | `-1` | Limits how many times each house may fire this superweapon. | Ares |
| [`SW.ShowCameo`](../manual/content/keys/sw.showcameo--superweapontype.md) | `yes` | Hides this superweapon's sidebar cameo when set to no. | Ares |
| [`SW.Sound`](../manual/content/keys/sw.sound--superweapontype.md) | `none` | Plays a sound at the target cell when the weapon is fired. | Ares |
| [`SW.TechLevel`](../manual/content/keys/sw.techlevel.md) | `0` | The tech level a house needs to have this superweapon. | Phobos |
| [`SW.TimerVisibility`](../manual/content/keys/sw.timervisibility--superweapontype.md) | `all` | Chooses which players see the countdown of a ShowTimer=yes superweapon. | Ares |
| [`SW.Unstoppable`](../manual/content/keys/sw.unstoppable--superweapontype.md) | `no` | Reads a flag that is meant to keep a running weapon from being switched off; it has no effect yet. | Ares |
| [`SW.UseAITargeting`](../manual/content/keys/sw.useaitargeting--superweapontype.md) | `no` | Fires at the cell the computer's rules pick, when a player clicks the cameo. | Ares |
| [`SW.VirtualCharge`](../manual/content/keys/sw.virtualcharge--superweapontype.md) | `no` | Keeps a weapon's charge while its house does not hold it. | Ares |
| [`SW.Warhead`](../manual/content/keys/sw.warhead--superweapontype.md) | `none` | Names the warhead a generic warhead, missile strike, lightning bolt or dominator blast detonates. | Ares |
| [`TabIndex`](../manual/content/keys/tabindex.md) | the cameo goes to the tab of support powers | The sidebar tab that shows the cameo of this superweapon, from 0 to 3. | Phobos |
| [`Text.Active`](../manual/content/keys/text.active--superweapontype.md) | `Activated` | Names the cameo caption of a charge-draining weapon while it runs. | Ares |
| [`Text.Charging`](../manual/content/keys/text.charging--superweapontype.md) | Charging | Names the cameo caption of a charge-draining weapon while it charges. | Ares |
| [`Text.Hold`](../manual/content/keys/text.hold--superweapontype.md) | On Hold | Names the cameo caption shown while the weapon is suspended. | Ares |
| [`Text.Preparing`](../manual/content/keys/text.preparing--superweapontype.md) | `none` | Reads a caption label for the weapon; it has no effect yet. | Ares |
| [`Text.Ready`](../manual/content/keys/text.ready--superweapontype.md) | `Ready` | Names the cameo caption shown while the weapon is ready. | Ares |
| [`UseWeeds`](../manual/content/keys/useweeds--superweapontype.md) | `no` | Lets the superweapon recharge by consuming weeds, as the TS chemical missile did. | Phobos |
| [`UseWeeds.Amount`](../manual/content/keys/useweeds.amount--superweapontype.md) | The [General] key for the weed capacity applies | Sets how much weed the superweapon consumes. | Phobos |
| [`UseWeeds.ReadinessAnimationPercentage`](../manual/content/keys/useweeds.readinessanimationpercentage--superweapontype.md) | `0.9` | Weed fraction at which the owning building shows its ready animation. | Phobos |
| [`UseWeeds.StorageTimer`](../manual/content/keys/useweeds.storagetimer--superweapontype.md) | `no` | Shows the stored-weed percentage as the sidebar counter instead of a time. | Phobos |

### TeamType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`ParaDropAircraft`](../manual/content/keys/paradropaircraft--teamtype.md) | `none` | The aircraft that brings the team by parachute. | Phobos |
| [`SetRecruitableOnLiberate`](../manual/content/keys/setrecruitableonliberate--teamtype.md) | The value of this key for all types applies | Same as the [General] value for this team. | Phobos |

### TechnoType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AIGuardAreaTargetingDelay`](../manual/content/keys/aiguardareatargetingdelay--technotype.md) | The value of this key for all types applies | Frames between area-guard scans for computer-owned technos. | Phobos |
| [`AINormalTargetingDelay`](../manual/content/keys/ainormaltargetingdelay--technotype.md) | The value of this key for all types applies | Frames between target scans for computer-owned technos. | Phobos |
| [`AIParadropMission`](../manual/content/keys/aiparadropmission--technotype.md) | `none` | The mission an infantry or vehicle type takes up where it lands, for a computer player. | Phobos |
| [`AirstrikeLineColor`](../manual/content/keys/airstrikelinecolor--technotype.md) | the value in `[AudioVisual]` | The color of the line from an airstrike designator to its target. | Phobos |
| [`AllowAirstrike`](../manual/content/keys/allowairstrike.md) | `CanC4` for a structure | Whether the object can be marked for an airstrike. | Phobos |
| [`Ammo.AddOnDeploy`](../manual/content/keys/ammo.addondeploy.md) | `0` | The shots it gains, or with a negative number loses, when it deploys. | Phobos |
| [`Ammo.AutoConvertType`](../manual/content/keys/ammo.autoconverttype--technotype.md) | `none` | Type the unit turns into on an ammo-based conversion. | Phobos |
| [`Ammo.AutoDeployMaximumAmount`](../manual/content/keys/ammo.autodeploymaximumamount.md) | `none` | The vehicle deploys by itself when it has at most this many shots. | Phobos |
| [`Ammo.AutoDeployMinimumAmount`](../manual/content/keys/ammo.autodeployminimumamount.md) | `none` | The vehicle deploys by itself when it has at least this many shots. | Phobos |
| [`Ammo.DeployUnlockMaximumAmount`](../manual/content/keys/ammo.deployunlockmaximumamount.md) | `none` | The vehicle can only deploy with at most this many shots. | Phobos |
| [`Ammo.DeployUnlockMinimumAmount`](../manual/content/keys/ammo.deployunlockminimumamount.md) | `none` | The vehicle can only deploy with at least this many shots. | Phobos |
| [`AmmoPipFrame`](../manual/content/keys/ammopipframe.md) | `13` | The frame of `PIPS2.SHP` for a shot the object has. | Phobos |
| [`AmmoPipOffset`](../manual/content/keys/ammopipoffset.md) | `0,0` | How far the ammunition pips are moved, in pixels. | Phobos |
| [`AmmoPipSize`](../manual/content/keys/ammopipsize.md) | ``Pips.Ammo.Size`` | The step in pixels from one ammunition pip to the next. | Phobos |
| [`AmmoPipWrapStartFrame`](../manual/content/keys/ammopipwrapstartframe.md) | `14` | The first frame of the pips with `PipWrap`. | Phobos |
| [`AreaGuardRange`](../manual/content/keys/areaguardrange--technotype.md) | The guard range of the type counts for area guard too | Scan range used while the techno is on area guard, replacing GuardRange. | Phobos |
| [`BuildLimitGroup.ExtraLimit.Types`](../manual/content/keys/buildlimitgroup.extralimit.types--technotype.md) | `none` | Owned types that raise the group limit. | Phobos |
| [`BuildLimitGroup.Types`](../manual/content/keys/buildlimitgroup.types--technotype.md) | `none` | Other types whose owned count limits building this type. | Phobos |
| [`ChronoDelay`](../manual/content/keys/chronodelay--technotype.md) | the value in `[General]` | The delay after a Chronosphere had to set the unit down on another cell than planned. | Phobos |
| [`ChronoDistanceFactor`](../manual/content/keys/chronodistancefactor--technotype.md) | the value in `[General]` | The distance, in leptons, that adds a frame to the delay after a jump. | Phobos |
| [`ChronoMinimumDelay`](../manual/content/keys/chronominimumdelay--technotype.md) | the value in `[General]` | The shortest delay after a jump, in frames. | Phobos |
| [`ChronoRangeMinimum`](../manual/content/keys/chronorangeminimum--technotype.md) | the value in `[General]` | The distance, in leptons, below which the delay after a jump is always the shortest. | Phobos |
| [`Chronoshift.WarpIn`](../manual/content/keys/chronoshift.warpin.md) | `WarpIn` of the unit | The animation where a Chronosphere sets the unit down. | Phobos |
| [`Chronoshift.WarpOut`](../manual/content/keys/chronoshift.warpout.md) | `WarpOut` of the unit | The animation where a Chronosphere takes the unit away. | Phobos |
| [`ChronoSphereDelay`](../manual/content/keys/chronospheredelay--technotype.md) | `0` | The frames in which the unit cannot act and cannot be hit after a Chronosphere moved it. | Phobos |
| [`ChronoSpherePreDelay`](../manual/content/keys/chronospherepredelay--technotype.md) | `60` | The frames before a Chronosphere moves the unit. | Phobos |
| [`ChronoTrigger`](../manual/content/keys/chronotrigger--technotype.md) | the value in `[General]` | Whether the delay after a jump depends on the distance. | Phobos |
| [`Cloak.KickOutParasite`](../manual/content/keys/cloak.kickoutparasite--technotype.md) | The value of this key for all types applies | A cloaking techno throws off a parasite attached to it. | Phobos |
| [`CloakAnims`](../manual/content/keys/cloakanims--technotype.md) | The value of this key for all types applies | Animations played where the techno starts to cloak. | Phobos |
| [`Convert.ComputerToHuman`](../manual/content/keys/convert.computertohuman--technotype.md) | `none` | Type the techno converts to when its owner changes from a computer to a human player. | Phobos |
| [`Convert.Deploy`](../manual/content/keys/convert.deploy--technotype.md) | `none` | The type an object becomes as it deploys. | Phobos |
| [`Convert.Health`](../manual/content/keys/convert.health--technotype.md) | `none` | Type the unit turns into on a health-based conversion. | Phobos |
| [`Convert.HumanToComputer`](../manual/content/keys/convert.humantocomputer--technotype.md) | `none` | Type the techno converts to when its owner changes from a human to a computer player. | Phobos |
| [`Convert.Undeploy`](../manual/content/keys/convert.undeploy--technotype.md) | `none` | Type the infantry converts to right after its Undeploy sequence. | Phobos |
| [`CrashSpin.Multiplier`](../manual/content/keys/crashspin.multiplier.md) | `1.0` | How fast an aircraft spins when it is shot down. | Phobos |
| [`CrateGoodie.RerollChance`](../manual/content/keys/crategoodie.rerollchance.md) | `0` | The chance that a crate picks another vehicle after it has picked this one. | Phobos |
| [`CrushForwardTiltPerFrame`](../manual/content/keys/crushforwardtiltperframe.md) | `-0.05` | How fast a vehicle tips forward while it crushes something, in radians each frame. | Phobos |
| [`CrushOverlayExtraForwardTilt`](../manual/content/keys/crushoverlayextraforwardtilt.md) | `0.02` | A tilt added at the end of the crushing of a wall or fence. | Phobos |
| [`CrushSlowdownMultiplier`](../manual/content/keys/crushslowdownmultiplier--technotype.md) | `1.0` | The share of its speed that a `OmniCrusher=yes` vehicle keeps while it drives over something. | Phobos |
| [`DamagedSpeed`](../manual/content/keys/damagedspeed--technotype.md) | `0.75` | The share of its speed a vehicle keeps below `ConditionYellow`. | Phobos |
| [`DecloakAnims`](../manual/content/keys/decloakanims--technotype.md) | The value of this key for all types applies | Animations played where the techno uncloaks. | Phobos |
| [`DefaultToGuardArea.AIModes`](../manual/content/keys/defaulttoguardarea.aimodes.md) | every slot | The weapon slots with which a `Gunner=yes` vehicle of a computer player guards an area. | Phobos |
| [`DefaultToGuardArea.Modes`](../manual/content/keys/defaulttoguardarea.modes.md) | every slot | The weapon slots with which a `Gunner=yes` vehicle with `DefaultToGuardArea=yes` guards an area. | Phobos |
| [`Deploy.NoPassenger`](../manual/content/keys/deploy.nopassenger.md) | `no` | The vehicle can only deploy while it is empty. | Phobos |
| [`Deploy.NoTiberium`](../manual/content/keys/deploy.notiberium.md) | `no` | The vehicle can only deploy while it carries no ore. | Phobos |
| [`Deploy.SkipPassengerUnload`](../manual/content/keys/deploy.skippassengerunload.md) | `no` | A deploy order never unloads the passengers. | Phobos |
| [`DeployDir`](../manual/content/keys/deploydir--technotype.md) | the game's | The facing a vehicle turns to before it deploys, from 0 for north to 7 for northwest. | Phobos |
| [`DeployForbidTypes`](../manual/content/keys/deployforbidtypes--technotype.md) | `none` | The unit ignores the deploy command when selected together with any of the listed types. | Phobos |
| [`DeployingAnim.KeepUnitVisible`](../manual/content/keys/deployinganim.keepunitvisible.md) | `no` | Whether the vehicle stays visible under its deploying animation. | Phobos |
| [`DeployingAnim.ReverseForUndeploy`](../manual/content/keys/deployinganim.reverseforundeploy.md) | `yes` | The animation plays backwards as the vehicle packs up. | Phobos |
| [`DeployingAnim.UseUnitDrawer`](../manual/content/keys/deployinganim.useunitdrawer.md) | `yes` | The animation has the colors of the vehicle. | Phobos |
| [`DeployingAnims`](../manual/content/keys/deployinganims.md) | `DeployingAnim` | The animation as it deploys. | Phobos |
| [`DestroyAnim.Random`](../manual/content/keys/destroyanim.random--technotype.md) | `yes` | Whether a vehicle has a random entry of `DestroyAnim`. | Phobos |
| [`DropPod.AirImage`](../manual/content/keys/droppod.airimage.md) | `POD` | The shape file of the falling pod, without `.shp`. | Phobos |
| [`DropPod.Angle`](../manual/content/keys/droppod.angle.md) | `DropPodAngle` | The angle of the fall, in radians. | Phobos |
| [`DropPod.AtmosphereEntry`](../manual/content/keys/droppod.atmosphereentry.md) | `AtmosphereEntry` | The animation at the start of the fall. | Phobos |
| [`DropPod.GroundAnim`](../manual/content/keys/droppod.groundanim.md) | `DropPod` | The animation of the landed pod: one for a pod from the east and one for a pod from the west. | Phobos |
| [`DropPod.Height`](../manual/content/keys/droppod.height.md) | `DropPodHeight` | The height at which the fall starts. | Phobos |
| [`DropPod.Puff`](../manual/content/keys/droppod.puff.md) | `DropPodPuff` | The animation at the landing. | Phobos |
| [`DropPod.Speed`](../manual/content/keys/droppod.speed.md) | `DropPodSpeed` | The speed of the fall. | Phobos |
| [`DropPod.Trailer`](../manual/content/keys/droppod.trailer.md) | `SMOKEY` | The animation the pod leaves behind. | Phobos |
| [`DropPod.Trailer.Attached`](../manual/content/keys/droppod.trailer.attached.md) | `no` | Whether the trail moves with the pod. | Phobos |
| [`DropPod.Trailer.SpawnDelay`](../manual/content/keys/droppod.trailer.spawndelay.md) | `6` | The frames between two animations of the trail. | Phobos |
| [`DropPod.Weapon`](../manual/content/keys/droppod.weapon.md) | `DropPodWeapon` | The weapon the pod fires at its landing place. | Phobos |
| [`DropPod.Weapon.HitLandOnly`](../manual/content/keys/droppod.weapon.hitlandonly.md) | `no` | Whether the weapon goes off once, where the pod lands. | Phobos |
| [`EmptyAmmoPipFrame`](../manual/content/keys/emptyammopipframe.md) | `none` | The frame of `PIPS2.SHP` for a shot it has used. | Phobos |
| [`EmptySpawnsPipFrame`](../manual/content/keys/emptyspawnspipframe.md) | `0` | The frame of the pip of a spawn that is away. | Phobos |
| [`ExitThroughRoof`](../manual/content/keys/exitthroughroof.md) | `yes` with `JumpJet=yes` or `BalloonHover=yes` | Whether the factory opens its roof, not its door, for the unit. | Phobos |
| [`Explodes.DuringBuildup`](../manual/content/keys/explodes.duringbuildup--technotype.md) | `yes` | Whether a structure with `Explodes=yes` also explodes while it is built up or sold. | Phobos |
| [`ExtendedAircraftMissions.FastScramble`](../manual/content/keys/extendedaircraftmissions.fastscramble.md) | `ExtendedAircraftMissions` | The aircraft takes off at once when its airfield is destroyed, instead of dying with it. | Phobos |
| [`FallingDownDamage`](../manual/content/keys/fallingdowndamage--technotype.md) | `1.0` | What an object loses when it falls to the ground. | Phobos |
| [`FallingDownDamage.AllowEMP`](../manual/content/keys/fallingdowndamage.allowemp--technotype.md) | `yes` | Whether an object that fell because of an EMP takes `FallingDownDamage`. | Phobos |
| [`FallingDownDamage.Water`](../manual/content/keys/fallingdowndamage.water.md) | `FallingDownDamage` | What an object loses when it falls on water, written as in `FallingDownDamage`. | Phobos |
| [`FiringForceScatter`](../manual/content/keys/firingforcescatter.md) | `yes` | The objects around the target scatter when the aircraft fires. | Phobos |
| [`FlyNoWobbles`](../manual/content/keys/flynowobbles--technotype.md) | `no` | The aircraft flies without bobbing up and down. | Phobos |
| [`ForbidParallelAIQueues`](../manual/content/keys/forbidparallelaiqueues.md) | `no` | Whether a computer player builds the type in one factory at a time. | Phobos |
| [`ForceShield.Effect`](../manual/content/keys/forceshield.effect--technotype.md) | The general key for organic objects applies | Per-type Force Shield effect on this organic unit. | Phobos |
| [`Harvester.CanGuardArea`](../manual/content/keys/harvester.canguardarea.md) | `no` | The harvester of a human player can guard an area. | Phobos |
| [`Harvester.CanGuardArea.RequireTarget`](../manual/content/keys/harvester.canguardarea.requiretarget.md) | `no` | Whether a harvester on area guard goes back to the ore when nothing to attack is in reach. | Phobos |
| [`HarvesterDumpAmount`](../manual/content/keys/harvesterdumpamount--technotype.md) | `0` | How much ore a harvester unloads at a time. | Phobos |
| [`HoverDrownable`](../manual/content/keys/hoverdrownable--technotype.md) | `yes` | Whether a hover unit that comes to a stop without power over water drowns. | Phobos |
| [`Image.ConditionRed`](../manual/content/keys/image.conditionred--technotype.md) | `none` | The image of the object below the red health threshold. | Phobos |
| [`Image.ConditionYellow`](../manual/content/keys/image.conditionyellow--technotype.md) | `none` | The image of the object below the yellow health threshold. | Phobos |
| [`InfantryAutoDeploy`](../manual/content/keys/infantryautodeploy--technotype.md) | `no` | Whether a soldier of a computer player deploys when its deployed weapon reaches its target. | Phobos |
| [`InitialSpawnsNumber`](../manual/content/keys/initialspawnsnumber--technotype.md) | The SpawnsNumber of the type applies | Number of spawns the spawner starts with instead of a full load. | Phobos |
| [`IronCurtain.Effect`](../manual/content/keys/ironcurtain.effect--technotype.md) | The general key for organic objects applies | Per-type Iron Curtain effect on this organic unit. | Phobos |
| [`IsALoaner`](../manual/content/keys/isaloaner.md) | as the game decides | Whether the aircraft counts as one that only visits the map. | Phobos |
| [`IsSimpleDeployer.ConsiderPathfinding`](../manual/content/keys/issimpledeployer.considerpathfinding.md) | `no` | The vehicle only deploys on a cell where it could drive, or where the type it becomes could. | Phobos |
| [`IsSimpleDeployer.DisallowedLandTypes`](../manual/content/keys/issimpledeployer.disallowedlandtypes.md) | `none` | The kinds of land on which it cannot deploy, such as `road,clear`. | Phobos |
| [`JumpjetClimbIgnoreBuilding`](../manual/content/keys/jumpjetclimbignorebuilding--technotype.md) | `no` | A jumpjet does not climb for structures. | Phobos |
| [`JumpjetRotateOnCrash`](../manual/content/keys/jumpjetrotateoncrash.md) | `yes` | A jumpjet spins as it crashes. | Phobos |
| [`JumpjetTilt`](../manual/content/keys/jumpjettilt--technotype.md) | the value in `[AudioVisual]` | Whether a flying vehicle leans forward as it moves and sideways as it turns. | Phobos |
| [`JumpjetTilt.ForwardAccelFactor`](../manual/content/keys/jumpjettilt.forwardaccelfactor--technotype.md) | the value in `[AudioVisual]` | How much the acceleration adds to the forward lean. | Phobos |
| [`JumpjetTilt.ForwardSpeedFactor`](../manual/content/keys/jumpjettilt.forwardspeedfactor--technotype.md) | the value in `[AudioVisual]` | How much the speed adds to the forward lean. | Phobos |
| [`JumpjetTilt.SidewaysRotationFactor`](../manual/content/keys/jumpjettilt.sidewaysrotationfactor--technotype.md) | the value in `[AudioVisual]` | How much the turn adds to the sideways lean. | Phobos |
| [`JumpjetTilt.SidewaysSpeedFactor`](../manual/content/keys/jumpjettilt.sidewaysspeedfactor--technotype.md) | the value in `[AudioVisual]` | How much the speed adds to the sideways lean. | Phobos |
| [`KeepTargetOnMove`](../manual/content/keys/keeptargetonmove.md) | `no` | A vehicle that is sent elsewhere goes on firing at its target for as long as its weapon reaches it. | Phobos |
| [`KeepTargetOnMove.ExtraDistance`](../manual/content/keys/keeptargetonmove.extradistance.md) | `0` | How much farther than its range the target can be, in cells. | Phobos |
| [`KeepTargetOnMove.NoMorePursuit`](../manual/content/keys/keeptargetonmove.nomorepursuit.md) | `yes` | The vehicle does not follow the target when the move is over. | Phobos |
| [`KeepTargetOnMove.Weapon`](../manual/content/keys/keeptargetonmove.weapon.md) | the one it would pick | The weapon slot that has to reach the target. | Phobos |
| [`LandingAnim`](../manual/content/keys/landinganim.md) | the game's | The animation where the unit lands. | Phobos |
| [`LandingDir`](../manual/content/keys/landingdir.md) | `PoseDir` | The facing at which an aircraft lands, from 0 to 255. | Phobos |
| [`LaserTargetColor`](../manual/content/keys/lasertargetcolor--technotype.md) | The value in `[AudioVisual]` | The entry of `[ColorAdd]` that tints a structure this type marks for an airstrike. | Phobos |
| [`MakesWake`](../manual/content/keys/makeswake.md) | the value of its locomotor in `[AudioVisual]` | Whether the object leaves a wake as it moves on water. | Phobos |
| [`MultiWeapon`](../manual/content/keys/multiweapon--technotype.md) | `no` | Whether a type picks among the weapons `Weapon1` to `Weapon<WeaponCount>` without having a turret for each. | Phobos |
| [`MultiWeapon.IsSecondary`](../manual/content/keys/multiweapon.issecondary.md) | every slot but the first | The slots that count as second weapons, for the sequences of a soldier and for keys about the secondary weapon. | Phobos |
| [`MultiWeapon.SelectCount`](../manual/content/keys/multiweapon.selectcount.md) | `2` | How many of the weapons of a `MultiWeapon=yes` type take part in the choice. | Phobos |
| [`NoAmmoWeapons`](../manual/content/keys/noammoweapons.md) | `none` | The weapon slots a type tries, first to last, while it is out of ammunition. | Phobos |
| [`NoAmmoWeapons.IgnoreNeverUse`](../manual/content/keys/noammoweapons.ignoreneveruse.md) | `yes` | Whether `NoAmmoWeapons` can take weapons with `NeverUse=yes`. | Phobos |
| [`NotHuman.RandomDeathSequence`](../manual/content/keys/nothuman.randomdeathsequence--technotype.md) | the value in `[General]` | Whether a `NotHuman=yes` soldier dies with a random one of its five death sequences. | Phobos |
| [`NoTurret.TrackTarget`](../manual/content/keys/noturret.tracktarget--technotype.md) | `no` | A vehicle without a turret turns to its target while its weapon reloads. | Phobos |
| [`OpenTopped.DecloakToFire`](../manual/content/keys/opentopped.decloaktofire--technotype.md) | The value of this key for all types applies | Whether a cloaked transport must uncloak for passengers to fire out. | Phobos |
| [`OpenTopped.FireWhileMoving`](../manual/content/keys/opentopped.firewhilemoving--technotype.md) | The value of this key for all types applies | Lets passengers fire out while the transport moves (the weapon's FireWhileMoving must also allow it). | Phobos |
| [`OpenTransport.FireWhileMoving`](../manual/content/keys/opentransport.firewhilemoving--technotype.md) | The value of this key for all types applies | Lets this passenger fire out of a moving transport. | Phobos |
| [`OreGathering.Anims`](../manual/content/keys/oregathering.anims.md) | the sparkles of the game | The animations in front of the harvester while it gathers. | Phobos |
| [`OreGathering.FramesPerDir`](../manual/content/keys/oregathering.framesperdir.md) | `15` | The frames of each of the eight facings in each entry of `OreGathering.Anims`. | Phobos |
| [`OreGathering.Tiberiums`](../manual/content/keys/oregathering.tiberiums.md) | the first entry for every kind | The kind of ore each entry of `OreGathering.Anims` is for. | Phobos |
| [`ParadropDelay`](../manual/content/keys/paradropdelay--technotype.md) | `5` | The frames between two paratroopers. | Phobos |
| [`ParadropEndDelay`](../manual/content/keys/paradropenddelay--technotype.md) | `5` | The frames the plane flies on after the last paratrooper. | Phobos |
| [`ParadropMission`](../manual/content/keys/paradropmission--technotype.md) | `none` | The mission an infantry or vehicle type takes up where it lands, for a human player. | Phobos |
| [`Parasite.AllowWaterExit`](../manual/content/keys/parasite.allowwaterexit--technotype.md) | naval parasites only | Whether a parasite can leave its victim on water. | Phobos |
| [`PenetratesTransport.DamageMultiplier`](../manual/content/keys/penetratestransport.damagemultiplier--technotype.md) | `1.0` | The multiplier for the damage to passengers. | Phobos |
| [`PenetratesTransport.FatalRateMultiplier`](../manual/content/keys/penetratestransport.fatalratemultiplier.md) | `1.0` | The multiplier for the `PenetratesTransport.FatalRate` of warheads that hit the object or the transport it is in. | Phobos |
| [`PenetratesTransport.Level`](../manual/content/keys/penetratestransport.level--technotype.md) | the value in `[CombatDamage]` | Whether a warhead reaches the passengers of a transport. | Phobos |
| [`PenetratesTransport.PassThroughMultiplier`](../manual/content/keys/penetratestransport.passthroughmultiplier.md) | `1.0` | The multiplier for the `PenetratesTransport.PassThrough` of warheads that hit the object or the transport it is in. | Phobos |
| [`PlayerGuardAreaTargetingDelay`](../manual/content/keys/playerguardareatargetingdelay--technotype.md) | The value of this key for all types applies | Frames between area-guard scans for human-owned technos. | Phobos |
| [`PlayerNormalTargetingDelay`](../manual/content/keys/playernormaltargetingdelay--technotype.md) | The value of this key for all types applies | Frames between target scans for human-owned technos. | Phobos |
| [`Power`](../manual/content/keys/power--technotype.md) | `0` | The power a unit makes, or uses with a negative number, when `[General]` has `UnitPowerDrain=yes`. | Phobos |
| [`Powered.KillSpawns`](../manual/content/keys/powered.killspawns.md) | `no` | Whether a structure without power gives up its target and loses its spawned aircraft in the air. | Phobos |
| [`Promote.EliteAnimation`](../manual/content/keys/promote.eliteanimation--technotype.md) | The value of this key for all types applies | Animation played on the techno when it becomes elite. | Phobos |
| [`Promote.VeteranAnimation`](../manual/content/keys/promote.veterananimation--technotype.md) | The value of this key for all types applies | Animation played on the techno when it becomes veteran. | Phobos |
| [`ProneSpeed`](../manual/content/keys/pronespeed.md) | as the game decides | The share of its speed a soldier has while prone. | Phobos |
| [`PsychicDetectable`](../manual/content/keys/psychicdetectable.md) | `yes` | Whether a structure with `PsychicDetectionRadius` shows the orders of the unit. | Phobos |
| [`RadarInvisibleToHouse`](../manual/content/keys/radarinvisibletohouse.md) | `enemies` | The houses whose radar leaves out an object with `RadarInvisible=yes`. | Phobos |
| [`RadarJamAffect`](../manual/content/keys/radarjamaffect--technotype.md) | `none` | Radar or spy-satellite buildings the jammer affects. | Phobos |
| [`RadarJamDelay`](../manual/content/keys/radarjamdelay--technotype.md) | The value of this key for all types applies | Frames between radar-jam updates. | Phobos |
| [`RadarJamIgnore`](../manual/content/keys/radarjamignore--technotype.md) | `none` | Radar or spy-satellite buildings the jammer never affects. | Phobos |
| [`ReloadInTransport`](../manual/content/keys/reloadintransport--technotype.md) | The value of this key for all types applies | An object with Ammo also reloads inside a transport. | Phobos |
| [`RetreatToEdge`](../manual/content/keys/retreattoedge.md) | `default` | The map edge a plane of a paradrop or an airstrike leaves over: `owner`, `closest` or `random`. | Phobos |
| [`RevealHouses`](../manual/content/keys/revealhouses--technotype.md) | the owner, and its allies with `AllyReveal` | The houses that see what the object sees, such as `owner`, `team`, `all` or `none`. | Phobos |
| [`ShadowSizeCharacteristicHeight`](../manual/content/keys/shadowsizecharacteristicheight.md) | the height the type flies at | The height in leptons at which a shadow has the size `AirShadowBaseScale`. | Phobos |
| [`ShowSpawnsPips`](../manual/content/keys/showspawnspips.md) | `yes` | Whether the object shows a pip for each spawned aircraft or missile. | Phobos |
| [`Sinkable`](../manual/content/keys/sinkable--technotype.md) | as the game decides | Whether the unit sinks when it is destroyed on water. | Phobos |
| [`Sinkable.SquidGrab`](../manual/content/keys/sinkable.squidgrab--technotype.md) | `yes` | Whether a ship sinks when a squid destroys it. | Phobos |
| [`SinkSpeed`](../manual/content/keys/sinkspeed--technotype.md) | `5` | How many leptons a sinking unit goes down each frame. | Phobos |
| [`SkipCrushSlowdown`](../manual/content/keys/skipcrushslowdown--technotype.md) | `no` | Whether a vehicle does not slow down while it crushes something. | Phobos |
| [`Slaved.OwnerWhenMasterKilled`](../manual/content/keys/slaved.ownerwhenmasterkilled.md) | `killer` | Who gets a slave when its miner is destroyed: `killer`, `master` for its old owner, or `neutral`. | Phobos |
| [`SpawnDistanceFromTarget`](../manual/content/keys/spawndistancefromtarget.md) | `none` | How far from the target the plane of a paradrop or an airstrike appears, in cells. | Phobos |
| [`Spawner.DelayFrames`](../manual/content/keys/spawner.delayframes--technotype.md) | 9 frames for a type that spawns missiles, otherwise 20 | Minimum frames between two spawns leaving the spawner. | Phobos |
| [`Spawner.RecycleAnim`](../manual/content/keys/spawner.recycleanim--technotype.md) | `none` | Animation played where a spawn is taken back in. | Phobos |
| [`SpawnFromEdge`](../manual/content/keys/spawnfromedge.md) | `default` | The map edge a plane for a paradrop or an airstrike comes from: `owner` for the edge of its owner, `closest` for the one closest to the target, or `random`. | Phobos |
| [`SpawnHeight`](../manual/content/keys/spawnheight.md) | `none` | How high above the ground the plane of a paradrop or an airstrike appears, in leptons. | Phobos |
| [`Spawns.Queue`](../manual/content/keys/spawns.queue--technotype.md) | `none` | Ordered list of aircraft types the spawner launches, so one spawner can carry mixed spawns. | Phobos |
| [`SpawnsPipFrame`](../manual/content/keys/spawnspipframe.md) | `1` | The frame of the pip of a spawn that is ready. | Phobos |
| [`SpawnsPipOffset`](../manual/content/keys/spawnspipoffset.md) | `0,0` | How far the spawn pips are moved, in pixels. | Phobos |
| [`SpawnsPipSize`](../manual/content/keys/spawnspipsize.md) | ``Pips.Generic.Size`` | The step in pixels from one spawn pip to the next. | Phobos |
| [`SubterraneanHeight`](../manual/content/keys/subterraneanheight--technotype.md) | `-256` | How deep a subterranean unit travels, in leptons. | Phobos |
| [`SubterraneanSpeed`](../manual/content/keys/subterraneanspeed--technotype.md) | its own speed | How fast a subterranean unit travels below the ground. | Phobos |
| [`SuppressKillWeapons`](../manual/content/keys/suppresskillweapons.md) | `no` | Whether the object sets off no `KillWeapon` as it is destroyed. | Phobos |
| [`SuppressKillWeapons.Types`](../manual/content/keys/suppresskillweapons.types.md) | every weapon | The weapons that `SuppressKillWeapons` holds back. | Phobos |
| [`TeamMember.ConsideredAs`](../manual/content/keys/teammember.consideredas.md) | `none` | The types in whose place a team can take this unit from the map. | Phobos |
| [`TiberiumEater.Anims`](../manual/content/keys/tiberiumeater.anims--technotype.md) | `none` | Animation played on each eaten cell. | Phobos |
| [`TiltsWhenCrushes.Overlays`](../manual/content/keys/tiltswhencrushes.overlays.md) | `TiltsWhenCrushes` | Whether the vehicle tilts as it crushes a wall or fence. | Phobos |
| [`TiltsWhenCrushes.Vehicles`](../manual/content/keys/tiltswhencrushes.vehicles.md) | `TiltsWhenCrushes` | Whether the vehicle tilts as it crushes a vehicle. | Phobos |
| [`TurretResponse`](../manual/content/keys/turretresponse.md) | `yes` | With `no`, the turret stays where it is when the target is gone. | Phobos |
| [`VeteranEmptyReload`](../manual/content/keys/veteranemptyreload--technotype.md) | The VeteranReload of the type, and then the general key, applies | Empty-clip reload-time multiplier granted by the EMPTY_RELOAD veteran or elite ability. | Phobos |
| [`VoiceEnterGrinder`](../manual/content/keys/voiceentergrinder.md) | `VoiceEnter` | The reply of a unit that is sent into a grinder. | Phobos |
| [`VoicePickup`](../manual/content/keys/voicepickup.md) | `VoiceMove` | The reply of a Carryall that is sent to pick up a vehicle. | Phobos |
| [`Wake`](../manual/content/keys/wake--technotype.md) | `Wake` in `[General]` | The animation behind the object as it moves on water. | Phobos |
| [`Wake.Grapple`](../manual/content/keys/wake.grapple.md) | `Wake` of the type | The animation around the object while a squid holds it. | Phobos |
| [`Wake.Sinking`](../manual/content/keys/wake.sinking.md) | `Wake` of the type | The animation around the object as it sinks. | Phobos |
| [`WarpAway`](../manual/content/keys/warpaway--technotype.md) | the value in `[General]` | The animation when the unit is erased from time. | Phobos |
| [`WarpIn`](../manual/content/keys/warpin--technotype.md) | `WarpOut` in `[General]` | The animation where the unit appears. | Phobos |
| [`WarpOut`](../manual/content/keys/warpout--technotype.md) | the value in `[General]` | The animation where the unit disappears. | Phobos |
| [`WaterImage.ConditionRed`](../manual/content/keys/waterimage.conditionred.md) | ``WaterImage.ConditionYellow`` | The type a vehicle on water is drawn as at or below `ConditionRed`. | Phobos |
| [`WaterImage.ConditionYellow`](../manual/content/keys/waterimage.conditionyellow.md) | `none` | The type a vehicle on water is drawn as at or below `ConditionYellow`. | Phobos |

### TechnoType, WarheadType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`DebrisMinimums`](../manual/content/keys/debrisminimums.md) | 0 for each type | The least number of pieces of each type of `DebrisTypes`. | Phobos |
| [`DebrisTypes.Limit`](../manual/content/keys/debristypes.limit.md) | yes with more than one entry in `DebrisTypes` | Whether the types of `DebrisTypes` are thrown once each at most, with `DebrisMaximums` pieces. | Phobos |

### Theater

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`HighRadarBrightness`](../manual/content/keys/highradarbrightness--theater.md) | `1.1` for SNOW, which keeps its original settings; `1.6` for every other theater | `HighRadarBrightness` has no effect on the radar. | OpenTS |
| [`ImageLetter`](../manual/content/keys/imageletter--theater.md) | Depends; see the page | `ImageLetter` is the letter that theater-named artwork carries as the second character of its file name. | OpenTS |
| [`IsArctic`](../manual/content/keys/isarctic--theater.md) | `yes` for SNOW, which keeps its original settings; `no` for every other theater | `IsArctic` picks which occupation bits terrain objects use in this theater. | OpenTS |
| [`IsIceGrowthEnabled`](../manual/content/keys/isicegrowthenabled--theater.md) | `yes` for SNOW, which keeps its original settings; `no` for every other theater | `IsIceGrowthEnabled` turns ice behavior on for a theater. | OpenTS |
| [`IsoRoot`](../manual/content/keys/isoroot--theater.md) | Depends; see the page | `IsoRoot` names the archive `<IsoRoot>.MIX`, which the game opens together with the theater's other two archives, `<Root>.MIX` from `Root` and `<Suffix>.MIX` from `Suffix`. | OpenTS |
| [`LowRadarBrightness`](../manual/content/keys/lowradarbrightness--theater.md) | `0.8` for SNOW, which keeps its original settings; `1.0` for every other theater | `LowRadarBrightness` scales a tile's radar color. | OpenTS |
| [`MMSuffix`](../manual/content/keys/mmsuffix--theater.md) | Depends; see the page | `MMSuffix` is the extension tried when a tile's own artwork is missing. | OpenTS |
| [`Root`](../manual/content/keys/root--theater.md) | Depends; see the page | `Root` names three theater files: | OpenTS |
| [`Suffix`](../manual/content/keys/suffix--theater.md) | Depends; see the page | A theater's artwork file extension; on a country, a value the engine never uses. | OpenTS |

### Tiberium

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Damage`](../manual/content/keys/damage--tiberium.md) | A tenth of the tiberium's `Power`, at least 1 | A weapon's damage per shot, or the damage an animation, particle or voxel animation deals. | Ares |
| [`Debris.Chance`](../manual/content/keys/debris.chance.md) | `33` | The percent chance that a chain reaction in a cell of this tiberium leaves debris. | Ares |
| [`ExplosionDamage`](../manual/content/keys/explosiondamage.md) | `[CombatDamage]` `TiberiumExplosionDamage` | The damage a tiberium chain reaction does in a cell of this tiberium. | Ares |
| [`ExplosionWarhead`](../manual/content/keys/explosionwarhead.md) | `[CombatDamage]` `C4Warhead` | The warhead of a tiberium chain reaction's blast in a cell of this tiberium. | Ares |
| [`Heal.Delay`](../manual/content/keys/heal.delay.md) | `[General]` `TiberiumHeal` | Minutes between Ares tiberium heal steps on this tiberium. | Ares |
| [`Heal.IStep`](../manual/content/keys/heal.istep.md) | `[General]` `IRepairStep` | Hitpoints an infantryman mends a step on this tiberium. | Ares |
| [`Heal.Step`](../manual/content/keys/heal.step.md) | `[General]` `RepairStep` | Hitpoints an aircraft mends a step on this tiberium. | Ares |
| [`Heal.UStep`](../manual/content/keys/heal.ustep.md) | `[General]` `URepairStep`, else `RepairStep` | Hitpoints a vehicle mends a step on this tiberium. | Ares |
| [`Warhead`](../manual/content/keys/warhead--tiberium.md) | `[CombatDamage]` `C4Warhead` | The WarheadType a weapon's shot uses, or the one an animation, particle or voxel animation delivers its own damage through. | Ares |

### TunnelType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`MaxSize`](../manual/content/keys/maxsize.md) | `0` | The largest Size of an object that may enter a tunnel network. | Ares |
| [`Passengers`](../manual/content/keys/passengers--tunneltype.md) | `0` | The most objects a house's hold in a tunnel network takes. | Ares |

### UnitType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Carryall.Allowed`](../manual/content/keys/carryall.allowed.md) | Depends; see the page | Whether a carryall may lift a vehicle of this type. | Ares |
| [`Convert.Deploy`](../manual/content/keys/convert.deploy--unittype.md) | `none` | The type a vehicle becomes as it deploys. | Ares |
| [`Convert.Land`](../manual/content/keys/convert.land--unittype.md) | none, so the vehicle keeps its type on land | The vehicle type this vehicle becomes on a cell that is not beach or water. | Ares |
| [`Convert.Script`](../manual/content/keys/convert.script--unittype.md) | none, so the vehicle keeps its type on the script line | The type a vehicle or soldier of this type becomes when its team runs a Convert type script line. | Ares |
| [`Convert.Water`](../manual/content/keys/convert.water--unittype.md) | none, so the vehicle keeps its type on water | The vehicle type this vehicle becomes on a beach or water cell. | Ares |
| [`Harvester.KickDelay`](../manual/content/keys/harvester.kickdelay.md) | `[General]` `SlaveMinerKickFrameDelay` | Idle frames before this slave miner vehicle sets off on its own; -1 for never. | Ares |
| [`Harvester.TooFarDistance`](../manual/content/keys/harvester.toofardistance.md) | Computed; see the page | The distance in cells within which this harvester reserves a free refinery. | Ares |
| [`HarvesterScanAfterUnload`](../manual/content/keys/harvesterscanafterunload--unittype.md) | the [General] value | With yes, a harvester that has unloaded goes to the nearest ore if that is closer than the ore it last mined. | Phobos |
| [`HunterSeeker.AscentSpeed`](../manual/content/keys/hunterseeker.ascentspeed.md) | `[General]` `HunterSeekerAscentSpeed` | Leptons this hunter seeker climbs each frame to a higher flight level after lift-off. | Ares |
| [`HunterSeeker.DescendProximity`](../manual/content/keys/hunterseeker.descendproximity.md) | `[General]` `HunterSeekerDescendProximity` | How close, in leptons, this hunter seeker gets to its target before it starts to come down. | Ares |
| [`HunterSeeker.DescentSpeed`](../manual/content/keys/hunterseeker.descentspeed.md) | `[General]` `HunterSeekerDescentSpeed` | Leptons this hunter seeker drops each frame to a lower flight level. | Ares |
| [`HunterSeeker.DetonateProximity`](../manual/content/keys/hunterseeker.detonateproximity.md) | `[General]` `HunterSeekerDetonateProximity` | How close, in leptons, this hunter seeker gets to its target before it goes off. | Ares |
| [`HunterSeeker.EmergeSpeed`](../manual/content/keys/hunterseeker.emergespeed.md) | `[General]` `HunterSeekerEmergeSpeed` | Leptons this hunter seeker climbs each frame while it lifts off. | Ares |
| [`Promote.EliteType`](../manual/content/keys/promote.elitetype--unittype.md) | none, so the vehicle keeps its type | The type an infantryman, vehicle or aircraft of this type becomes when it is promoted to elite. | Ares |
| [`Promote.VeteranType`](../manual/content/keys/promote.veterantype--unittype.md) | none, so the vehicle keeps its type | The type an infantryman, vehicle or aircraft of this type becomes when it is promoted to veteran. | Ares |
| [`Totable`](../manual/content/keys/totable.md) | `yes` | Whether a carryall may pick this vehicle up. | OpenYR |
| [`TurretBob`](../manual/content/keys/turretbob--unittype.md) | `no` | With `yes`, the turret and barrel of a voxel vehicle shift up by the hull's frame number. | OpenYR |
| [`VoiceIFVRepair`](../manual/content/keys/voiceifvrepair--unittype.md) | [AudioVisual] VoiceIFVRepair for the FV type; VoiceAttack for other types | The voice a vehicle of this type answers an order to repair with. | Ares |
| [`WreckReleasesPassengers`](../manual/content/keys/wreckreleasespassengers--unittype.md) | `yes` | A vehicle whose artwork sets `DeathFrames` above `0` becomes a wreck when it is destroyed, and stays on the map until its `MaxDeathCounter` passes. | OpenYR |

### VoxelAnimType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`LaserTrail.Types`](../manual/content/keys/lasertrail.types--voxelanimtype.md) | `none` | Laser trail types drawn behind the projectile, read from the projectile's Image section. | Phobos |
| [`Trailer.SpawnDelay`](../manual/content/keys/trailer.spawndelay.md) | every even frame of the game | The frames between two animations of the trail of voxel debris. | Phobos |

### WarheadType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AffectsAbovePercent`](../manual/content/keys/affectsabovepercent.md) | `0%` | The share of its strength a target must have more than. | Phobos |
| [`AffectsAir`](../manual/content/keys/affectsair.md) | `yes` | Whether the warhead acts on objects in the air. | Phobos |
| [`AffectsBelowPercent`](../manual/content/keys/affectsbelowpercent.md) | `100%` | The largest share of its strength a target can have left. | Phobos |
| [`AffectsEnemies`](../manual/content/keys/affectsenemies.md) | `yes` | With no, the warhead does nothing to objects whose owner is not an ally of its attacker. | Ares |
| [`AffectsGround`](../manual/content/keys/affectsground.md) | `yes` | Whether the warhead acts on objects on the ground. | Phobos |
| [`AffectsInvokerOnly`](../manual/content/keys/affectsinvokeronly.md) | `no` | Whether the warhead acts only on the object that fired it. | Phobos |
| [`AffectsInvokerOnly.IgnoreInvokerState`](../manual/content/keys/affectsinvokeronly.ignoreinvokerstate--warheadtype.md) | the value in `[CombatDamage]` | Whether a warhead with `AffectsInvokerOnly` does nothing when no object fired it. | Phobos |
| [`AffectsInvokerOnly.Reverse`](../manual/content/keys/affectsinvokeronly.reverse.md) | `no` | Whether `AffectsInvokerOnly` works the other way round and spares only the firer. | Phobos |
| [`AffectsNeutral`](../manual/content/keys/affectsneutral.md) | `yes` | Whether the warhead acts on objects of neutral houses. | Phobos |
| [`AffectsOwner`](../manual/content/keys/affectsowner--warheadtype.md) | The value of AffectsAllies | Whether a warhead affects the objects of the house that fired it. | Ares |
| [`AffectsUnderground`](../manual/content/keys/affectsunderground.md) | `no` | Whether the warhead hurts vehicles that are digging underground. | Phobos |
| [`AffectsVeterancy`](../manual/content/keys/affectsveterancy.md) | ``all`` | The ranks of the objects the warhead acts on. | Phobos |
| [`AirstrikeTargets`](../manual/content/keys/airstriketargets.md) | `buildings` | The kinds of object that can be marked. | Phobos |
| [`AllowDamageOnSelf`](../manual/content/keys/allowdamageonself--warheadtype.md) | the value in `[General]` | Whether the area damage of the warhead also hurts the object that fired it. | Phobos |
| [`AllowZeroDamage`](../manual/content/keys/allowzerodamage--warheadtype.md) | no, so a blast with no damage does nothing | Lets a blast with no damage still reach the objects in its spread. | Ares |
| [`Ammo`](../manual/content/keys/ammo--warheadtype.md) | `0` | The rounds the targets gain, or lose with a number below 0. | Phobos |
| [`AnimList.CreateAll`](../manual/content/keys/animlist.createall.md) | `no` | Whether all animations of `AnimList` play. | Phobos |
| [`AnimList.CreationInterval`](../manual/content/keys/animlist.creationinterval.md) | `0` | How many bursts of a shooter go by without an animation after one with it. | Phobos |
| [`AnimList.PickRandom`](../manual/content/keys/animlist.pickrandom.md) | `no` | Whether the animation is picked from `AnimList` at random. | Phobos |
| [`AnimList.ScatterMax`](../manual/content/keys/animlist.scattermax.md) | `0` | The largest distance in cells of the animation from the burst. | Phobos |
| [`AnimList.ScatterMin`](../manual/content/keys/animlist.scattermin.md) | `0` | The least distance in cells of the animation from the burst. | Phobos |
| [`AnimZAdjust`](../manual/content/keys/animzadjust.md) | ``WarheadAnimZAdjust`` | The `ZAdjust` of the warhead's animations. | Phobos |
| [`ApplyModifiersOnNegativeDamage`](../manual/content/keys/applymodifiersonnegativedamage--warheadtype.md) | The value of this key for all types applies | Verses and PercentAtMax also change healing. | Phobos |
| [`ApplyPerTargetEffectsOnDetonate`](../manual/content/keys/applypertargeteffectsondetonate--warheadtype.md) | the value in `[CombatDamage]` | Whether the effects on targets come when the projectile bursts. | Phobos |
| [`AttachEffect.Animation`](../manual/content/keys/attacheffect.animation--warheadtype.md) | `none` | The animation shown on an object while an attached effect lasts. | Ares |
| [`AttachEffect.AnimResetOnReapply`](../manual/content/keys/attacheffect.animresetonreapply--warheadtype.md) | `no` | `AttachEffect.AnimResetOnReapply=yes` restarts the effect animation when a hit restarts an effect the object already carries. | Ares |
| [`AttachEffect.ArmorMultiplier`](../manual/content/keys/attacheffect.armormultiplier--warheadtype.md) | `1.0` | Divides the damage an object takes while an attached effect lasts. | Ares |
| [`AttachEffect.AttachTypes`](../manual/content/keys/attacheffect.attachtypes--warheadtype.md) | `none` | Phobos attached effect types the warhead puts on each object its projectile bursts on. | Phobos |
| [`AttachEffect.Cloakable`](../manual/content/keys/attacheffect.cloakable--warheadtype.md) | `no` | Whether an object can cloak while an attached effect lasts. | Ares |
| [`AttachEffect.Cumulative`](../manual/content/keys/attacheffect.cumulative--warheadtype.md) | `no` | `AttachEffect.Cumulative=yes` makes every hit of this warhead add a new copy of its effect, each with its own duration and animation, and their multipliers combine. | Ares |
| [`AttachEffect.CumulativeRefreshAll`](../manual/content/keys/attacheffect.cumulativerefreshall--warheadtype.md) | `no` | With yes, a cumulative effect at its limit restarts every matching instance. | Phobos |
| [`AttachEffect.CumulativeRefreshAll.OnAttach`](../manual/content/keys/attacheffect.cumulativerefreshall.onattach--warheadtype.md) | `no` | With yes, adding an instance of a cumulative effect also restarts the matching ones. | Phobos |
| [`AttachEffect.CumulativeRefreshSameSourceOnly`](../manual/content/keys/attacheffect.cumulativerefreshsamesourceonly--warheadtype.md) | `yes` | Whether only instances from the same firer and warhead count as matching when a cumulative effect restarts. | Phobos |
| [`AttachEffect.CumulativeRemoveMaxCounts`](../manual/content/keys/attacheffect.cumulativeremovemaxcounts--warheadtype.md) | `none` | For each removed cumulative type, the most instances the warhead removes. | Phobos |
| [`AttachEffect.CumulativeRemoveMinCounts`](../manual/content/keys/attacheffect.cumulativeremovemincounts--warheadtype.md) | `none` | For each removed cumulative type, the fewest working instances there must be for the warhead to remove any. | Phobos |
| [`AttachEffect.CumulativeSourceMaxCount`](../manual/content/keys/attacheffect.cumulativesourcemaxcount--warheadtype.md) | `-1` | The most instances of a cumulative effect the object can hold from this warhead and the same firer. | Phobos |
| [`AttachEffect.DiscardOnEntry`](../manual/content/keys/attacheffect.discardonentry--warheadtype.md) | `no` | Whether an attached effect is removed when the object leaves the map. | Ares |
| [`AttachEffect.Duration`](../manual/content/keys/attacheffect.duration--warheadtype.md) | `0` | How many frames an attached effect lasts; 0 attaches nothing. | Ares |
| [`AttachEffect.DurationOverrides`](../manual/content/keys/attacheffect.durationoverrides--warheadtype.md) | `none` | Durations that replace the Duration of the effects the warhead attaches, one for each. | Phobos |
| [`AttachEffect.FirepowerMultiplier`](../manual/content/keys/attacheffect.firepowermultiplier--warheadtype.md) | `1.0` | Multiplies the damage of the shots an object fires while an attached effect lasts. | Ares |
| [`AttachEffect.ForceDecloak`](../manual/content/keys/attacheffect.forcedecloak--warheadtype.md) | `no` | Whether attaching an effect uncloaks the object. | Ares |
| [`AttachEffect.PenetratesIronCurtain`](../manual/content/keys/attacheffect.penetratesironcurtain--warheadtype.md) | `no` | Whether an effect can be attached to an object under the Iron Curtain or a Force Shield. | Ares |
| [`AttachEffect.RemoveGroups`](../manual/content/keys/attacheffect.removegroups--warheadtype.md) | `none` | Groups of Phobos attached effect types the warhead removes from the object. | Phobos |
| [`AttachEffect.RemoveTypes`](../manual/content/keys/attacheffect.removetypes--warheadtype.md) | `none` | Phobos attached effect types the warhead removes from the object. | Phobos |
| [`AttachEffect.ReplaceLongerDuration`](../manual/content/keys/attacheffect.replacelongerduration--warheadtype.md) | [General] AttachEffect.ReplaceLongerDuration, which is no by default | With yes, attaching an effect again restarts it even when it has more time left than the new duration. | Phobos |
| [`AttachEffect.ROFMultiplier`](../manual/content/keys/attacheffect.rofmultiplier--warheadtype.md) | `1.0` | Multiplies the reload time of an object while an attached effect lasts. | Ares |
| [`AttachEffect.SpeedMultiplier`](../manual/content/keys/attacheffect.speedmultiplier--warheadtype.md) | `1.0` | Multiplies the movement speed of an object while an attached effect lasts. | Ares |
| [`AttachEffect.TemporalHidesAnim`](../manual/content/keys/attacheffect.temporalhidesanim--warheadtype.md) | `no` | Whether an attached effect's animation is hidden while a temporal weapon warps the object out. | Ares |
| [`BridgeAbsoluteDestroyer`](../manual/content/keys/bridgeabsolutedestroyer.md) | yes for the warhead `[CombatDamage]` `IonCannonWarhead` names, no for every other | With yes, this warhead damages a bridge without the BridgeStrength roll. | Ares |
| [`BuildingSell`](../manual/content/keys/buildingsell.md) | `no` | Whether the targets that are structures are sold. | Phobos |
| [`BuildingSell.IgnoreUnsellable`](../manual/content/keys/buildingsell.ignoreunsellable.md) | `no` | Whether `BuildingSell` also sells structures with `Unsellable=yes`. | Phobos |
| [`BuildingUndeploy`](../manual/content/keys/buildingundeploy.md) | `no` | Whether the targets with `UndeploysInto` turn back into their vehicle. | Phobos |
| [`BuildingUndeploy.Leave`](../manual/content/keys/buildingundeploy.leave.md) | `no` | Whether the vehicle drives away after `BuildingUndeploy`. | Phobos |
| [`CanKill`](../manual/content/keys/cankill.md) | `yes` | Whether the warhead can destroy its target. | Phobos |
| [`CellSpread.Cylinder`](../manual/content/keys/cellspread.cylinder.md) | `no` | Whether the reach of the warhead ignores height. | Phobos |
| [`CellSpread.MaxAffect`](../manual/content/keys/cellspread.maxaffect--warheadtype.md) | -1, so an object takes every hit | The most hits one object takes from one blast of this warhead. | Ares |
| [`ChangeOwner`](../manual/content/keys/changeowner.md) | `no` | Whether the targets join the firer's house. | Phobos |
| [`ChangeOwner.MindControlAnim`](../manual/content/keys/changeowner.mindcontrolanim.md) | ``ControlledAnimationType`` | The animation shown on a target that `ChangeOwner.SetAsMindControl` took over. | Phobos |
| [`ChangeOwner.SetAsMindControl`](../manual/content/keys/changeowner.setasmindcontrol.md) | `no` | Whether `ChangeOwner` counts as mind control, which can be undone. | Phobos |
| [`CLIsBlack`](../manual/content/keys/clisblack.md) | `no` | Whether the flash darkens its place instead of lighting it. | Phobos |
| [`CombatAlert.Suppress`](../manual/content/keys/combatalert.suppress.md) | yes when Malicious=no, else no | With yes, a hit from this warhead raises no combat alert. | Phobos |
| [`CombatLightChance`](../manual/content/keys/combatlightchance.md) | `100%` | The chance that the warhead flashes. | Phobos |
| [`CombatLightDetailLevel`](../manual/content/keys/combatlightdetaillevel--warheadtype.md) | the value in `[AudioVisual]` | The lowest detail level at which the flash of the warhead shows. | Phobos |
| [`CombatLightDetailLevel.CheckColored`](../manual/content/keys/combatlightdetaillevel.checkcolored--warheadtype.md) | the value in `[AudioVisual]` | Whether `CombatLightDetailLevel` also counts for the flash of warheads that set `CLDisableRed`, `CLDisableGreen` or `CLDisableBlue`. | Phobos |
| [`CombatLightSize`](../manual/content/keys/combatlightsize.md) | 0, so the damage sets the size | The size of the light flash this warhead's explosion makes, as a share of the largest flash. | Ares |
| [`Conventional.IgnoreUnits`](../manual/content/keys/conventional.ignoreunits--warheadtype.md) | the value in `[General]` | Whether a `Conventional=yes` warhead splashes when it hits a ship. | Phobos |
| [`CreateAnimsOnZeroDamage`](../manual/content/keys/createanimsonzerodamage--warheadtype.md) | the value in `[General]` | Whether the animation of the warhead also plays for a damage of 0. | Phobos |
| [`CreateGap`](../manual/content/keys/creategap.md) | `0` | The cells around the burst that are covered with the shroud for the other houses. | Phobos |
| [`Crit.ActiveChanceAnims`](../manual/content/keys/crit.activechanceanims.md) | `none` | Animations the burst always shows while the warhead has a critical hit chance. | Phobos |
| [`Crit.AffectsAbovePercent`](../manual/content/keys/crit.affectsabovepercent.md) | `0` | The share of health, from 0 to 1, an object must be above for the warhead's critical hits to land on it. | Phobos |
| [`Crit.AffectsBelowPercent`](../manual/content/keys/crit.affectsbelowpercent.md) | `1` | The highest share of health, from 0 to 1, an object can have for the warhead's critical hits to land on it. | Phobos |
| [`Crit.AffectsHouse`](../manual/content/keys/crit.affectshouse.md) | `all` | Whose objects the warhead's critical hits can land on, judged from the house that fired the projectile. | Phobos |
| [`Crit.AffectsTarget`](../manual/content/keys/crit.affectstarget.md) | `all` | The kinds of object, and the ground under them, that the warhead's critical hits can land on. | Phobos |
| [`Crit.AnimList`](../manual/content/keys/crit.animlist.md) | `none` | Animations the burst shows instead of AnimList when a critical hit lands, or on each object hit. | Phobos |
| [`Crit.AnimList.CreateAll`](../manual/content/keys/crit.animlist.createall.md) | `no` | With yes, a critical hit plays every animation in Crit.AnimList. | Phobos |
| [`Crit.AnimList.PickRandom`](../manual/content/keys/crit.animlist.pickrandom.md) | `no` | With yes, the critical hit animation is picked from Crit.AnimList at random. | Phobos |
| [`Crit.AnimOnAffectedTargets`](../manual/content/keys/crit.animonaffectedtargets--warheadtype.md) | [CombatDamage] Crit.AnimOnAffectedTargets, which is no by default | With yes, Crit.AnimList plays on each object hit and the burst keeps its AnimList animation. | Phobos |
| [`Crit.ApplyChancePerTarget`](../manual/content/keys/crit.applychancepertarget--warheadtype.md) | [CombatDamage] Crit.ApplyChancePerTarget, which is no by default | With yes, each object the burst reaches gets its own critical hit roll. | Phobos |
| [`Crit.Chance`](../manual/content/keys/crit.chance.md) | `0` | The chance, from 0 to 1, that the warhead deals a critical hit where its projectile bursts. | Phobos |
| [`Crit.ExtraDamage`](../manual/content/keys/crit.extradamage.md) | `0` | The damage a critical hit adds to each object it lands on. | Phobos |
| [`Crit.ExtraDamage.ApplyFirepowerMult`](../manual/content/keys/crit.extradamage.applyfirepowermult--warheadtype.md) | [CombatDamage] Crit.ExtraDamage.ApplyFirepowerMult, which is no by default | With yes, a critical hit's damage is multiplied by the firer's firepower bonuses. | Phobos |
| [`Crit.SuppressWhenIntercepted`](../manual/content/keys/crit.suppresswhenintercepted--warheadtype.md) | [CombatDamage] Crit.SuppressWhenIntercepted, which is no by default | With yes, a projectile shot down by an interceptor deals no critical hits. | Phobos |
| [`Crit.Warhead`](../manual/content/keys/crit.warhead.md) | `none` | A warhead a critical hit sets off on each object it lands on, in place of plain extra damage. | Phobos |
| [`Crit.Warhead.FullDetonation`](../manual/content/keys/crit.warhead.fulldetonation.md) | `yes` | With no, the Crit.Warhead deals its blast damage only. | Phobos |
| [`Culling.BelowHealth`](../manual/content/keys/culling.belowhealth.md) | 0 for a rookie or veteran firer, -1 for an elite one | The health below which a Culling warhead culls its victim, for every firer veterancy. | OpenYR |
| [`Culling.Chance`](../manual/content/keys/culling.chance.md) | `100` | The percent chance that a Culling warhead culls a weak victim, for every firer veterancy. | Ares |
| [`Culling.EliteBelowHealth`](../manual/content/keys/culling.elitebelowhealth.md) | `-1` | The health below which an elite firer's Culling warhead culls its victim. | Ares |
| [`Culling.EliteChance`](../manual/content/keys/culling.elitechance.md) | Culling.Chance | The percent chance that a elite firer's Culling warhead culls a weak victim. | Ares |
| [`Culling.RookieBelowHealth`](../manual/content/keys/culling.rookiebelowhealth.md) | `0` | The health below which a rookie firer's Culling warhead culls its victim. | Ares |
| [`Culling.RookieChance`](../manual/content/keys/culling.rookiechance.md) | Culling.Chance | The percent chance that a rookie firer's Culling warhead culls a weak victim. | Ares |
| [`Culling.VeteranBelowHealth`](../manual/content/keys/culling.veteranbelowhealth.md) | `0` | The health below which a veteran firer's Culling warhead culls its victim. | Ares |
| [`Culling.VeteranChance`](../manual/content/keys/culling.veteranchance.md) | Culling.Chance | The percent chance that a veteran firer's Culling warhead culls a weak victim. | Ares |
| [`Damage.Deployed`](../manual/content/keys/damage.deployed.md) | `100%` | The share of this warhead's damage that a deployed infantryman takes. | Ares |
| [`DamageAirThreshold`](../manual/content/keys/damageairthreshold.md) | `0` | How far above the ground a blast of this warhead must be to damage objects in the air. | Ares |
| [`DamageAlliesMultiplier`](../manual/content/keys/damagealliesmultiplier--warheadtype.md) | the value in `[CombatDamage]` | The multiplier for the damage to objects of houses allied with the firer. | Phobos |
| [`DamageAlliesMultiplier.Berzerk`](../manual/content/keys/damagealliesmultiplier.berzerk--warheadtype.md) | the value in `[CombatDamage]` | The multiplier for the damage to objects of allied houses when the firer is berzerk. | Phobos |
| [`DamageEnemiesMultiplier`](../manual/content/keys/damageenemiesmultiplier--warheadtype.md) | the value in `[CombatDamage]` | The multiplier for the damage to objects of other houses. | Phobos |
| [`DamageEnemiesMultiplier.Berzerk`](../manual/content/keys/damageenemiesmultiplier.berzerk--warheadtype.md) | the value in `[CombatDamage]` | The multiplier for the damage to objects of other houses when the firer is berzerk. | Phobos |
| [`DamageOwnerMultiplier`](../manual/content/keys/damageownermultiplier--warheadtype.md) | the value in `[CombatDamage]` | The multiplier for the damage to objects of the same house as the firer. | Phobos |
| [`DamageOwnerMultiplier.Berzerk`](../manual/content/keys/damageownermultiplier.berzerk--warheadtype.md) | the value in `[CombatDamage]` | The multiplier for the damage to objects of the same house when the firer is berzerk. | Phobos |
| [`DamageSourceHealthMultiplier`](../manual/content/keys/damagesourcehealthmultiplier.md) | `0` | How much the strength the firer has left adds to the damage. | Phobos |
| [`DamageTargetHealthMultiplier`](../manual/content/keys/damagetargethealthmultiplier.md) | `0` | How much the strength the target has left adds to the damage. | Phobos |
| [`DeathWeapon.Suppress`](../manual/content/keys/deathweapon.suppress--warheadtype.md) | `none` | Object types whose death weapon does not go off when this warhead kills them. | Ares |
| [`DeathWeapon.SuppressInfantry`](../manual/content/keys/deathweapon.suppressinfantry--warheadtype.md) | `no` | With yes, infantry this warhead kills set off no death weapon. | Ares |
| [`DeathWeapon.SuppressVehicles`](../manual/content/keys/deathweapon.suppressvehicles--warheadtype.md) | `no` | With yes, vehicles this warhead kills set off no death weapon. | Ares |
| [`Debris.Conventional`](../manual/content/keys/debris.conventional--warheadtype.md) | the value in `[General]` | Whether the warhead throws no debris when it bursts on water. | Phobos |
| [`DebrisAnims`](../manual/content/keys/debrisanims--warheadtype.md) | ``MetallicDebris`` | The debris animations of a warhead without `DebrisTypes`. | Phobos |
| [`DecloakDamagedTargets`](../manual/content/keys/decloakdamagedtargets--warheadtype.md) | the [General] value | With no, a cloaked object hit by this warhead stays cloaked. | Phobos |
| [`DetonateOnAllMapObjects`](../manual/content/keys/detonateonallmapobjects.md) | `no` | Whether the shot bursts on every object of the map that the other keys name, instead of at its target. | Phobos |
| [`DetonateOnAllMapObjects.AffectsHouse`](../manual/content/keys/detonateonallmapobjects.affectshouse.md) | ``none`` | The owners of the objects the shot bursts on. | Phobos |
| [`DetonateOnAllMapObjects.AffectsTarget`](../manual/content/keys/detonateonallmapobjects.affectstarget.md) | ``none`` | The kinds of objects the shot bursts on. | Phobos |
| [`DetonateOnAllMapObjects.AffectTypes`](../manual/content/keys/detonateonallmapobjects.affecttypes.md) | every type | The types of object the shot bursts on. | Phobos |
| [`DetonateOnAllMapObjects.Full`](../manual/content/keys/detonateonallmapobjects.full.md) | `yes` | Whether the shot bursts on each object as if it was fired at it. | Phobos |
| [`DetonateOnAllMapObjects.IgnoreTypes`](../manual/content/keys/detonateonallmapobjects.ignoretypes.md) | `none` | The types of object the shot does not burst on. | Phobos |
| [`DetonateOnAllMapObjects.RequireVerses`](../manual/content/keys/detonateonallmapobjects.requireverses.md) | `no` | Whether the shot leaves out objects whose armor its `Verses` makes immune. | Phobos |
| [`DieSound.Override`](../manual/content/keys/diesound.override--warheadtype.md) | none, so the type's DieSound= plays | The sound played where this warhead destroys an object, in place of the object type's DieSound. | Ares |
| [`DisableWeapons.Duration`](../manual/content/keys/disableweapons.duration--warheadtype.md) | 0, so the warhead jams nothing | Keeps the objects a warhead hits from firing for this many frames. | Ares |
| [`EffectsRequireDamage`](../manual/content/keys/effectsrequiredamage.md) | `no` | With yes, the extra effects of a warhead reach an object only when the hit damages it by at least one point. | Ares |
| [`EffectsRequireVerses`](../manual/content/keys/effectsrequireverses.md) | `yes` | With no, the extra effects of a warhead reach an object whose armor has a Verses of 0%. | Ares |
| [`ElectricAssaultLevel`](../manual/content/keys/electricassaultlevel.md) | `1` | The charge that a weapon with this warhead adds to the structure it overpowers. | Phobos |
| [`EMP.Cap`](../manual/content/keys/emp.cap.md) | -1, so a hit sets the stun to its duration unless the object already has more | How an EMP.Duration hit combines with the stun frames an object already has. | Ares |
| [`EMP.Duration`](../manual/content/keys/emp.duration.md) | 0, so the warhead stuns nothing through this key | Makes a warhead stun the objects its blast damages for this many frames, or reactivate them when negative. | Ares |
| [`EMP.Sparkles`](../manual/content/keys/emp.sparkles--warheadtype.md) | The [General] EMPulseSparkles animation | The animation shown on an object this warhead stuns, in place of EMPulseSparkles. | Ares |
| [`Flash.Duration`](../manual/content/keys/flash.duration--warheadtype.md) | 0, so the warhead causes no flash | The frames an object flashes after this warhead hits it. | Ares |
| [`InfDeathAnim`](../manual/content/keys/infdeathanim.md) | (none) | The animation an infantryman dies with when this warhead kills him, in place of InfDeath. | Ares |
| [`IonCannon`](../manual/content/keys/ioncannon.md) | `no` | With yes, this warhead sets off an ion cannon blast where it goes off. | Ares |
| [`IonCannon.Beam`](../manual/content/keys/ioncannon.beam.md) | `[General]` `IonBeam` | The second animation the ion cannon blast this warhead sets off plays. | Ares |
| [`IonCannon.Blast`](../manual/content/keys/ioncannon.blast.md) | `[General]` `IonBlast` | The animation the ion cannon blast this warhead sets off plays on land. | Ares |
| [`IonCannon.Damage`](../manual/content/keys/ioncannon.damage.md) | `[CombatDamage]` `IonCannonDamage` | The damage of the ion cannon blast this warhead sets off. | Ares |
| [`IonCannon.Ripple`](../manual/content/keys/ioncannon.ripple.md) | 0, so the warhead shows no shockwave; 79 with IonCannon=yes | The frames of the ion cannon's shockwave that this warhead shows where it goes off. | Ares |
| [`IonCannon.Rock`](../manual/content/keys/ioncannon.rock.md) | `yes` | With no, the ion cannon blast this warhead sets off does not rock voxel units. | Ares |
| [`IonCannon.Warhead`](../manual/content/keys/ioncannon.warhead.md) | `[CombatDamage]` `IonCannonWarhead` | The warhead that deals the damage of the ion cannon blast this warhead sets off. | Ares |
| [`IronCurtain.Cap`](../manual/content/keys/ironcurtain.cap--warheadtype.md) | -1, so a hit sets the curtain to its duration unless the object already has more | How an IronCurtain.Duration hit combines with the curtain time an object already has. | Ares |
| [`IronCurtain.Duration`](../manual/content/keys/ironcurtain.duration--warheadtype.md) | 0, so the warhead puts nothing under the Iron Curtain | Puts the objects a warhead hits under the Iron Curtain for this many frames, or shortens their curtain when negative. | Ares |
| [`IronCurtain.Flash`](../manual/content/keys/ironcurtain.flash--warheadtype.md) | [AudioVisual] IronCurtainFlash, which defaults to yes | Whether this warhead's hits on Iron Curtained or force-shielded objects make a flash over them. | Ares |
| [`IvanBomb.Detonate`](../manual/content/keys/ivanbomb.detonate.md) | `no` | Whether the warhead sets off the Ivan bombs on its targets. | Phobos |
| [`IvanBomb.Detonate.AffectsParasite`](../manual/content/keys/ivanbomb.detonate.affectsparasite.md) | `no` | Whether `IvanBomb.Detonate` also sets off the bomb on a parasite in the target. | Phobos |
| [`IvanBomb.Detonate.AffectTypes`](../manual/content/keys/ivanbomb.detonate.affecttypes.md) | every type | The object types whose bombs `IvanBomb.Detonate` sets off, by the type that planted the bomb. | Phobos |
| [`IvanBomb.Detonate.PenetratesGarrison`](../manual/content/keys/ivanbomb.detonate.penetratesgarrison.md) | `no` | Whether `IvanBomb.Detonate` also sets off bombs on soldiers in a structure. | Phobos |
| [`IvanBomb.Detonate.PenetratesTransport`](../manual/content/keys/ivanbomb.detonate.penetratestransport.md) | `no` | Whether `IvanBomb.Detonate` also sets off bombs on passengers. | Phobos |
| [`IvanBomb.Detonate.SameInvokerOnly`](../manual/content/keys/ivanbomb.detonate.sameinvokeronly.md) | `yes` | Whether `IvanBomb.Detonate` sets off only the bombs that its firer planted. | Phobos |
| [`JumpjetAccel`](../manual/content/keys/jumpjetaccel--warheadtype.md) | the value of the vehicle | The `JumpjetAccel` of vehicles that the warhead lifts. | Phobos |
| [`JumpjetClimb`](../manual/content/keys/jumpjetclimb--warheadtype.md) | the value of the vehicle | The `JumpjetClimb` of vehicles that the warhead lifts. | Phobos |
| [`JumpjetCrash`](../manual/content/keys/jumpjetcrash--warheadtype.md) | the value of the vehicle | The `JumpjetCrash` of vehicles that the warhead lifts. | Phobos |
| [`JumpjetDeviation`](../manual/content/keys/jumpjetdeviation--warheadtype.md) | the value of the vehicle | The `JumpjetDeviation` of vehicles that the warhead lifts. | Phobos |
| [`JumpjetHeight`](../manual/content/keys/jumpjetheight--warheadtype.md) | the value of the vehicle | The `JumpjetHeight` of vehicles that the warhead lifts. | Phobos |
| [`JumpjetNoWobbles`](../manual/content/keys/jumpjetnowobbles--warheadtype.md) | the value of the vehicle | The `JumpjetNoWobbles` of vehicles that the warhead lifts. | Phobos |
| [`JumpjetSpeed`](../manual/content/keys/jumpjetspeed--warheadtype.md) | the value of the vehicle | The `JumpjetSpeed` of vehicles that the warhead lifts. | Phobos |
| [`JumpjetTurnRate`](../manual/content/keys/jumpjetturnrate--warheadtype.md) | the value of the vehicle | The `JumpjetTurnRate` of vehicles that the warhead lifts. | Phobos |
| [`JumpjetWobbles`](../manual/content/keys/jumpjetwobbles--warheadtype.md) | the value of the vehicle | The `JumpjetWobbles` of vehicles that the warhead lifts. | Phobos |
| [`KillDriver`](../manual/content/keys/killdriver.md) | `no` | With yes, a hit takes the driver of a vehicle in place of damaging it. | Ares |
| [`KillDriver.Chance`](../manual/content/keys/killdriver.chance.md) | `100%` | The chance that a hit takes the driver of a vehicle that has met every other condition. | Ares |
| [`KillDriver.KillBelowPercent`](../manual/content/keys/killdriver.killbelowpercent.md) | `100%` | The share of its health a vehicle must be at or below for the warhead to take its driver. | Ares |
| [`KillDriver.Owner`](../manual/content/keys/killdriver.owner.md) | `special` | The house that takes a vehicle whose driver a KillDriver warhead killed. | Ares |
| [`KillDriver.RemoveVeterancy`](../manual/content/keys/killdriver.removeveterancy.md) | `no` | With yes, a vehicle whose driver was killed goes back to the rookie rank. | Ares |
| [`KillWeapon`](../manual/content/keys/killweapon.md) | `none` | A weapon that goes off on each object the warhead destroys. | Phobos |
| [`KillWeapon.AffectsHouse`](../manual/content/keys/killweapon.affectshouse.md) | ``all`` | The owners of destroyed objects that `KillWeapon` goes off on. | Phobos |
| [`KillWeapon.AffectsTarget`](../manual/content/keys/killweapon.affectstarget.md) | ``all`` | The kinds of destroyed objects that `KillWeapon` goes off on. | Phobos |
| [`KillWeapon.OnFirer`](../manual/content/keys/killweapon.onfirer.md) | `none` | A weapon that goes off on the firer for each object the warhead destroys. | Phobos |
| [`KillWeapon.OnFirer.AffectsHouse`](../manual/content/keys/killweapon.onfirer.affectshouse.md) | ``all`` | The owners of destroyed objects that `KillWeapon.OnFirer` answers. | Phobos |
| [`KillWeapon.OnFirer.AffectsTarget`](../manual/content/keys/killweapon.onfirer.affectstarget.md) | ``all`` | The kinds of destroyed objects that `KillWeapon.OnFirer` answers. | Phobos |
| [`LaunchSW`](../manual/content/keys/launchsw.md) | no superweapon is launched | Lists the superweapons that go off at the cell where this warhead bursts. | Phobos |
| [`LaunchSW.IgnoreDesignators`](../manual/content/keys/launchsw.ignoredesignators.md) | `yes` | With no, the superweapons of LaunchSW fire only where one of the firing house's designators covers the cell. | Phobos |
| [`LaunchSW.IgnoreInhibitors`](../manual/content/keys/launchsw.ignoreinhibitors.md) | `no` | With yes, the superweapons of LaunchSW fire even where an enemy inhibitor covers the cell. | Phobos |
| [`LaunchSW.RealLaunch`](../manual/content/keys/launchsw.reallaunch.md) | `yes` | With no, the superweapons of LaunchSW fire even when the firing house does not own them or has them uncharged. | Phobos |
| [`Malicious`](../manual/content/keys/malicious.md) | `yes` | With no, a hit by this warhead does not raise the harvester or base under attack alert. | Ares |
| [`MergeBuildingDamage`](../manual/content/keys/mergebuildingdamage--warheadtype.md) | the value in `[CombatDamage]` | Whether a structure takes the damage to all its cells in reach as one hit. | Phobos |
| [`MindControl.Anim`](../manual/content/keys/mindcontrol.anim.md) | ``ControlledAnimationType`` | The animation shown on objects that the warhead controls. | Phobos |
| [`MindControl.Permanent`](../manual/content/keys/mindcontrol.permanent--warheadtype.md) | `no` | With yes, a mind control warhead takes its target for good, as the psychic dominator does. | Ares |
| [`MindControl.ThreatDelay`](../manual/content/keys/mindcontrol.threatdelay--warheadtype.md) | the value in `[General]` | The frames in which units do not pick an object that was just mind controlled as their target. | Phobos |
| [`Nonprovocative`](../manual/content/keys/nonprovocative.md) | `no` | Whether the warhead goes unanswered. | Phobos |
| [`NotHuman.DeathSequence`](../manual/content/keys/nothuman.deathsequence.md) | the usual sequence | The death sequence, from 1 to 5, of a soldier with `NotHuman=yes`. | Phobos |
| [`NukeFlash.Duration`](../manual/content/keys/nukeflash.duration--warheadtype.md) | 30 for the warhead named NUKE, 0 for any other warhead | Frames the map-wide nuclear flash lasts when a projectile with this warhead explodes; 0 for no flash. | Ares |
| [`Parasite.CullingTarget`](../manual/content/keys/parasite.cullingtarget.md) | ``infantry`` | The kinds of victim that the first bite kills. | Phobos |
| [`Parasite.DisableParticleSystem`](../manual/content/keys/parasite.disableparticlesystem--warheadtype.md) | the value in `[CombatDamage]` | Whether the bites of the parasite make no sparks. | Phobos |
| [`Parasite.GrappleAnim`](../manual/content/keys/parasite.grappleanim--warheadtype.md) | the value in `[AudioVisual]` | The animation of a naval parasite that holds a ship. | Phobos |
| [`Parasite.ParticleSystem`](../manual/content/keys/parasite.particlesystem.md) | ``DefaultSparkSystem`` | The particle system of the parasite's bites. | Phobos |
| [`Particle.AlphaImageIsLightFlash`](../manual/content/keys/particle.alphaimageislightflash--warheadtype.md) | The [AudioVisual] key WarheadParticleAlphaImageIsLightFlash applies | Per-warhead override of WarheadParticleAlphaImageIsLightFlash. | Phobos |
| [`PenetratesTransport.CleanSound`](../manual/content/keys/penetratestransport.cleansound.md) | `none` | The sound of a shot that kills the last passenger. | Phobos |
| [`PenetratesTransport.DamageAll`](../manual/content/keys/penetratestransport.damageall.md) | `no` | Whether the damage goes to all passengers. | Phobos |
| [`PenetratesTransport.DamageMultiplier`](../manual/content/keys/penetratestransport.damagemultiplier--warheadtype.md) | `1.0` | The multiplier for the damage to passengers. | Phobos |
| [`PenetratesTransport.FatalRate`](../manual/content/keys/penetratestransport.fatalrate.md) | `0%` | The chance that a passenger who is reached dies at once. | Phobos |
| [`PenetratesTransport.Level`](../manual/content/keys/penetratestransport.level--warheadtype.md) | `0` | Whether a warhead reaches the passengers of a transport. | Phobos |
| [`PenetratesTransport.PassThrough`](../manual/content/keys/penetratestransport.passthrough.md) | `100%` | The chance that `PenetratesTransport.Level` reaches a passenger. | Phobos |
| [`PlayAnimAboveSurface`](../manual/content/keys/playanimabovesurface.md) | `no` | Whether the animation of a burst under the ground plays on the ground above it. | Phobos |
| [`PlayAnimUnderground`](../manual/content/keys/playanimunderground.md) | `yes` | Whether the animation plays for a burst under the ground. | Phobos |
| [`PreImpactAnim`](../manual/content/keys/preimpactanim.md) | `NUKEBALL` for the warhead named `NUKE`, otherwise none, so the blast goes off at once | An animation played where a projectile with this warhead hits, before the blast goes off. | Ares |
| [`PreImpactAnim.Moves`](../manual/content/keys/preimpactanim.moves.md) | `no` | With yes, a projectile with this warhead goes off where its PreImpactAnim ends. | Ares |
| [`PreventCrewEscape`](../manual/content/keys/preventcrewescape.md) | `no` | Whether the crew of a vehicle or structure the warhead destroys dies with it. | Phobos |
| [`PreventOccupantEscape`](../manual/content/keys/preventoccupantescape.md) | `no` | Whether the soldiers in a structure the warhead destroys die with it. | Phobos |
| [`PreventPassengerEscape`](../manual/content/keys/preventpassengerescape.md) | `no` | Whether the passengers of a transport the warhead destroys die with it. | Phobos |
| [`PreventScatter`](../manual/content/keys/preventscatter.md) | `no` | With yes, an object this warhead damages does not scatter because of the hit. | Ares |
| [`Psychedelic.StackingMode`](../manual/content/keys/psychedelic.stackingmode--warheadtype.md) | the value in `[CombatDamage]` | How a hit changes the time a target is still berzerk. | Phobos |
| [`RelativeDamage`](../manual/content/keys/relativedamage--warheadtype.md) | no, so the warhead hurts by the damage its shot carries | Makes the warhead hurt by a share of the victim's strength. | Ares |
| [`RelativeDamage.Aircraft`](../manual/content/keys/relativedamage.aircraft--warheadtype.md) | 0, so a aircraft takes no damage | The percentage a RelativeDamage warhead takes from a aircraft. | Ares |
| [`RelativeDamage.Buildings`](../manual/content/keys/relativedamage.buildings--warheadtype.md) | 0, so a structure takes no damage | The percentage a RelativeDamage warhead takes from a structure. | Ares |
| [`RelativeDamage.Infantry`](../manual/content/keys/relativedamage.infantry--warheadtype.md) | 0, so a soldier or Organic vehicle takes no damage | The percentage a RelativeDamage warhead takes from a soldier or Organic vehicle. | Ares |
| [`RelativeDamage.Terrain`](../manual/content/keys/relativedamage.terrain.md) | 0, so a terrain object takes no damage | The percentage a RelativeDamage warhead takes from a terrain object such as a tree. | Ares |
| [`RelativeDamage.Vehicles`](../manual/content/keys/relativedamage.vehicles--warheadtype.md) | 0, so a vehicle that is neither Organic nor ConsideredAircraft takes no damage | The percentage a RelativeDamage warhead takes from a vehicle that is neither Organic nor ConsideredAircraft. | Ares |
| [`RemoveDisguise`](../manual/content/keys/removedisguise.md) | `no` | With yes, a hit from this warhead strips the disguise of a soldier or vehicle, a permanent one included. | Phobos |
| [`RemoveMindControl`](../manual/content/keys/removemindcontrol.md) | `no` | With yes, a hit from this warhead frees an object from conventional mind control. | Phobos |
| [`RemoveMindControl.Silent`](../manual/content/keys/removemindcontrol.silent--warheadtype.md) | the [AudioVisual] value | With yes, an object this warhead frees from mind control plays no release sound. | Phobos |
| [`RemoveParasite`](../manual/content/keys/removeparasite.md) | yes for damage below 0 | Whether a hit removes the parasite from the target. | Phobos |
| [`RemoveParasite.Allow`](../manual/content/keys/removeparasite.allow.md) | every type | The parasites that `RemoveParasite` removes. | Phobos |
| [`RemoveParasite.Disallow`](../manual/content/keys/removeparasite.disallow.md) | `none` | The parasites that `RemoveParasite` leaves alone. | Phobos |
| [`ReturnWarhead`](../manual/content/keys/returnwarhead.md) | `none` | A warhead that each target turns on the firer. | Phobos |
| [`ReturnWarhead.AffectsHouse`](../manual/content/keys/returnwarhead.affectshouse.md) | ``all`` | The houses whose firers `ReturnWarhead` strikes, as seen from the target. | Phobos |
| [`ReturnWarhead.AffectsTarget`](../manual/content/keys/returnwarhead.affectstarget.md) | ``all`` | The kinds of firer that `ReturnWarhead` strikes. | Phobos |
| [`ReturnWarhead.ApplyChancePerTarget`](../manual/content/keys/returnwarhead.applychancepertarget--warheadtype.md) | the value in `[CombatDamage]` | Whether the chance of `ReturnWarhead` is rolled for each target. | Phobos |
| [`ReturnWarhead.Chance`](../manual/content/keys/returnwarhead.chance.md) | `100%` | The chance of `ReturnWarhead`. | Phobos |
| [`ReturnWarhead.Damage`](../manual/content/keys/returnwarhead.damage.md) | `0` | The damage of `ReturnWarhead`. | Phobos |
| [`ReturnWarhead.FullDetonation`](../manual/content/keys/returnwarhead.fulldetonation.md) | `yes` | Whether `ReturnWarhead` bursts as if it was fired. | Phobos |
| [`Reveal`](../manual/content/keys/reveal.md) | `0` | The cells around the burst that are revealed to the firer's house. | Phobos |
| [`ReverseEngineer`](../manual/content/keys/reverseengineer.md) | `no` | Whether the firer's house learns to build the types of the targets. | Phobos |
| [`Ripple.Radius`](../manual/content/keys/ripple.radius.md) | 0, so the warhead shows no shockwave | The older name of IonCannon.Ripple: the frames of the ion cannon's shockwave a warhead shows. | Ares |
| [`Rocker.AmplitudeMultiplier`](../manual/content/keys/rocker.amplitudemultiplier.md) | `1.0` | The multiplier for how hard a `Rocker` warhead rocks vehicles. | Phobos |
| [`Rocker.AmplitudeOverride`](../manual/content/keys/rocker.amplitudeoverride.md) | the damage of the blast | The damage that sets how hard a `Rocker` warhead rocks vehicles. | Phobos |
| [`ShakeIsLocal`](../manual/content/keys/shakeislocal--warheadtype.md) | the value in `[General]` | Whether the warhead shakes the screen only when its burst is on the screen. | Phobos |
| [`Shield.AbsorbPercent`](../manual/content/keys/shield.absorbpercent--warheadtype.md) | The hit shield type's AbsorbPercent | The AbsorbPercent this warhead's hits use, in place of the shield type's. | Phobos |
| [`Shield.AffectTypes`](../manual/content/keys/shield.affecttypes--warheadtype.md) | `none` | The shield types the warhead's Shield keys apply to; empty for every type. | Phobos |
| [`Shield.AttachTypes`](../manual/content/keys/shield.attachtypes--warheadtype.md) | `none` | Shield types the warhead gives to the objects it hits. | Phobos |
| [`Shield.Break`](../manual/content/keys/shield.break--warheadtype.md) | `no` | With yes, the warhead breaks an active shield before its damage lands. | Phobos |
| [`Shield.Break.Types`](../manual/content/keys/shield.break.types--warheadtype.md) | Shield.AffectTypes, and every shield type when that is empty too | The shield types a Shield.Break warhead breaks; empty for those Shield.AffectTypes lists. | Phobos |
| [`Shield.BreakAnim`](../manual/content/keys/shield.breakanim--warheadtype.md) | The shield type's BreakAnim | Animations, one picked at random, played when this warhead breaks a shield. | Phobos |
| [`Shield.BreakWeapon`](../manual/content/keys/shield.breakweapon--warheadtype.md) | The shield type's BreakWeapon | A weapon set off at the object when this warhead breaks its shield. | Phobos |
| [`Shield.HitAnim`](../manual/content/keys/shield.hitanim--warheadtype.md) | The shield type's HitAnim | Animations, one picked at random, played when this warhead damages a shield. | Phobos |
| [`Shield.HitFlash`](../manual/content/keys/shield.hitflash--warheadtype.md) | `yes` | With no, this warhead's hits on a shield make no hit flash. | Phobos |
| [`Shield.InheritStateOnReplace`](../manual/content/keys/shield.inheritstateonreplace--warheadtype.md) | `no` | With yes, a shield attached by Shield.ReplaceOnly takes the share of strength of the shield it replaces. | Phobos |
| [`Shield.MinimumReplaceDelay`](../manual/content/keys/shield.minimumreplacedelay--warheadtype.md) | `0` | Frames a shield must have been down before Shield.ReplaceNonRespawning replaces it. | Phobos |
| [`Shield.PassPercent`](../manual/content/keys/shield.passpercent--warheadtype.md) | The hit shield type's PassPercent | The PassPercent this warhead's hits use, in place of the shield type's. | Phobos |
| [`Shield.Penetrate`](../manual/content/keys/shield.penetrate--warheadtype.md) | `no` | With yes, the warhead goes through shields to the object behind them. | Phobos |
| [`Shield.Penetrate.Types`](../manual/content/keys/shield.penetrate.types--warheadtype.md) | Shield.AffectTypes, and every shield type when that is empty too | The shield types this warhead goes through; empty for those Shield.AffectTypes lists. | Phobos |
| [`Shield.ReceivedDamage.Maximum`](../manual/content/keys/shield.receiveddamage.maximum--warheadtype.md) | The hit shield type's ReceivedDamage.Maximum | The most damage this warhead does to a shield, in place of the shield type's. | Phobos |
| [`Shield.ReceivedDamage.MaxMultiplier`](../manual/content/keys/shield.receiveddamage.maxmultiplier--warheadtype.md) | `1.0` | Scales the most damage this warhead does to a shield. | Phobos |
| [`Shield.ReceivedDamage.Minimum`](../manual/content/keys/shield.receiveddamage.minimum--warheadtype.md) | The hit shield type's ReceivedDamage.Minimum | The least damage this warhead does to a shield, in place of the shield type's. | Phobos |
| [`Shield.ReceivedDamage.MinMultiplier`](../manual/content/keys/shield.receiveddamage.minmultiplier--warheadtype.md) | `1.0` | Scales the least damage this warhead does to a shield. | Phobos |
| [`Shield.RemoveAll`](../manual/content/keys/shield.removeall--warheadtype.md) | `no` | With yes, the warhead takes any shield from the objects it hits, whatever its type. | Phobos |
| [`Shield.RemoveTypes`](../manual/content/keys/shield.removetypes--warheadtype.md) | `none` | Shield types the warhead takes from the objects it hits. | Phobos |
| [`Shield.ReplaceNonRespawning`](../manual/content/keys/shield.replacenonrespawning--warheadtype.md) | `no` | With yes, the attach type replaces a shield that is down and cannot come back. | Phobos |
| [`Shield.ReplaceOnly`](../manual/content/keys/shield.replaceonly--warheadtype.md) | `no` | With yes, the warhead attaches shields only where it removed one. | Phobos |
| [`Shield.Respawn.Amount`](../manual/content/keys/shield.respawn.amount--warheadtype.md) | The shield type’s Respawn | The strength a broken shield returns with while the override is in force. | Phobos |
| [`Shield.Respawn.Anim`](../manual/content/keys/shield.respawn.anim--warheadtype.md) | The shield type’s Respawn.Anim | Animations played when a shield respawns while the override is in force. | Phobos |
| [`Shield.Respawn.Duration`](../manual/content/keys/shield.respawn.duration--warheadtype.md) | `0` | Frames for which the warhead’s respawn keys replace the shield type’s. | Phobos |
| [`Shield.Respawn.Rate`](../manual/content/keys/shield.respawn.rate--warheadtype.md) | The shield type’s Respawn.Rate | Game minutes a broken shield waits to return while the override is in force. | Phobos |
| [`Shield.Respawn.RestartInCombat`](../manual/content/keys/shield.respawn.restartincombat--warheadtype.md) | The shield type’s Respawn.RestartInCombat | Replaces Respawn.RestartInCombat while the override is in force. | Phobos |
| [`Shield.Respawn.RestartInCombatDelay`](../manual/content/keys/shield.respawn.restartincombatdelay--warheadtype.md) | The shield type’s Respawn.RestartInCombatDelay | Replaces Respawn.RestartInCombatDelay, in frames, while the override is in force. | Phobos |
| [`Shield.Respawn.RestartTimer`](../manual/content/keys/shield.respawn.restarttimer--warheadtype.md) | `no` | With yes, the warhead restarts a running respawn wait. | Phobos |
| [`Shield.Respawn.Types`](../manual/content/keys/shield.respawn.types--warheadtype.md) | Shield.AffectTypes | Shield types the warhead’s respawn keys affect. | Phobos |
| [`Shield.Respawn.Weapon`](../manual/content/keys/shield.respawn.weapon--warheadtype.md) | The shield type’s Respawn.Weapon | The weapon set off on the object when a shield respawns while the override is in force. | Phobos |
| [`Shield.SelfHealing.Amount`](../manual/content/keys/shield.selfhealing.amount--warheadtype.md) | The shield type’s SelfHealing | The strength a shield regains each step while the override is in force. | Phobos |
| [`Shield.SelfHealing.Duration`](../manual/content/keys/shield.selfhealing.duration--warheadtype.md) | `0` | Frames for which the warhead’s self-healing keys replace the shield type’s. | Phobos |
| [`Shield.SelfHealing.Rate`](../manual/content/keys/shield.selfhealing.rate--warheadtype.md) | The shield type’s SelfHealing.Rate | Game minutes between self-healing steps while the override is in force. | Phobos |
| [`Shield.SelfHealing.RestartInCombat`](../manual/content/keys/shield.selfhealing.restartincombat--warheadtype.md) | The shield type’s SelfHealing.RestartInCombat | Replaces SelfHealing.RestartInCombat while the override is in force. | Phobos |
| [`Shield.SelfHealing.RestartInCombatDelay`](../manual/content/keys/shield.selfhealing.restartincombatdelay--warheadtype.md) | The shield type’s SelfHealing.RestartInCombatDelay | Replaces SelfHealing.RestartInCombatDelay, in frames, while the override is in force. | Phobos |
| [`Shield.SelfHealing.RestartTimer`](../manual/content/keys/shield.selfhealing.restarttimer--warheadtype.md) | `no` | With yes, the warhead restarts a running self-healing wait. | Phobos |
| [`Shield.SelfHealing.Types`](../manual/content/keys/shield.selfhealing.types--warheadtype.md) | Shield.AffectTypes | Shield types the warhead’s self-healing keys affect. | Phobos |
| [`Shield.SkipHitAnim`](../manual/content/keys/shield.skiphitanim--warheadtype.md) | `no` | With yes, this warhead's hits on a shield play no hit animation. | Phobos |
| [`Sonar.Duration`](../manual/content/keys/sonar.duration.md) | 0, which has no effect | The frames an object hit by the warhead is kept from cloaking. | Ares |
| [`SplashList`](../manual/content/keys/splashlist--warheadtype.md) | the `SplashList` in `[CombatDamage]` | The animations of a `Conventional=yes` warhead that bursts on water. | Phobos |
| [`SplashList.CreateAll`](../manual/content/keys/splashlist.createall.md) | `no` | Whether all animations of `SplashList` play. | Phobos |
| [`SplashList.CreationInterval`](../manual/content/keys/splashlist.creationinterval.md) | `0` | How many bursts of a shooter go by without an animation after one with it. | Phobos |
| [`SplashList.PickRandom`](../manual/content/keys/splashlist.pickrandom.md) | `no` | Whether the animation is picked from `SplashList` at random. | Phobos |
| [`SplashList.ScatterMax`](../manual/content/keys/splashlist.scattermax.md) | `0` | The largest distance in cells of the animation from the burst. | Phobos |
| [`SplashList.ScatterMin`](../manual/content/keys/splashlist.scattermin.md) | `0` | The least distance in cells of the animation from the burst. | Phobos |
| [`SuppressReflectDamage`](../manual/content/keys/suppressreflectdamage.md) | `no` | With yes, damage this warhead deals is not reflected. | Phobos |
| [`SuppressReflectDamage.Groups`](../manual/content/keys/suppressreflectdamage.groups.md) | `none` | The attached effect groups whose types do not reflect damage from this warhead, with SuppressReflectDamage=yes. | Phobos |
| [`SuppressReflectDamage.Types`](../manual/content/keys/suppressreflectdamage.types.md) | `none` | The attached effect types that do not reflect damage from this warhead, with SuppressReflectDamage=yes. | Phobos |
| [`SuppressRevengeWeapons`](../manual/content/keys/suppressrevengeweapons.md) | `no` | With yes, objects this warhead destroys set off no RevengeWeapon. | Phobos |
| [`SuppressRevengeWeapons.Types`](../manual/content/keys/suppressrevengeweapons.types.md) | `none` | The revenge weapons that SuppressRevengeWeapons=yes stops. | Phobos |
| [`Taunt`](../manual/content/keys/taunt.md) | `no` | Whether the targets attack the firer. | Phobos |
| [`Temporal.ApplyMultiplier`](../manual/content/keys/temporal.applymultiplier--warheadtype.md) | the value in `[CombatDamage]` | Whether the firepower of the firer and the armor bonuses of the target change the speed of the warp. | Phobos |
| [`Temporal.ApplyVersus`](../manual/content/keys/temporal.applyversus--warheadtype.md) | the value in `[CombatDamage]` | Whether the armor of the target slows down the warp of a temporal warhead. | Phobos |
| [`Temporal.HealthFactor`](../manual/content/keys/temporal.healthfactor--warheadtype.md) | 0, so the warp does not depend on health | How far the health an object has lost shortens the warp it takes to erase it. | Ares |
| [`TransactMoney`](../manual/content/keys/transactmoney--warheadtype.md) | `0` | The credits the firing house gains where the warhead bursts; a negative number takes them. | Phobos |
| [`TransactMoney.Display.AtFirer`](../manual/content/keys/transactmoney.display.atfirer--warheadtype.md) | `no` | With yes, the TransactMoney text shows over the firer instead of the burst point. | Phobos |
| [`UnitLost.Suppress`](../manual/content/keys/unitlost.suppress--warheadtype.md) | no, so a killed unit is announced | Stops the unit-lost announcement for a unit this warhead kills. | Ares |
| [`UnlimboDetonate`](../manual/content/keys/unlimbodetonate.md) | `no` | Whether a firer that left the map with its shot comes back where the shot bursts. | Phobos |
| [`UnlimboDetonate.ForceLocation`](../manual/content/keys/unlimbodetonate.forcelocation.md) | `no` | Whether the firer is put down exactly where the shot bursts. | Phobos |
| [`UnlimboDetonate.KeepSelected`](../manual/content/keys/unlimbodetonate.keepselected.md) | `yes` | Whether the firer is selected again if it was before. | Phobos |
| [`UnlimboDetonate.KeepTarget`](../manual/content/keys/unlimbodetonate.keeptarget.md) | `yes` | Whether the firer keeps its target. | Phobos |
| [`VoiceDie.Override`](../manual/content/keys/voicedie.override--warheadtype.md) | none, so the type's VoiceDie= plays | The voice played where this warhead destroys an object, in place of the object type's VoiceDie. | Ares |

### WeaponType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Abductor`](../manual/content/keys/abductor.md) | `no` | With yes, a hit from this weapon pulls its target into the firer's passenger hold instead of damaging it. | Ares |
| [`Abductor.AbductBelowPercent`](../manual/content/keys/abductor.abductbelowpercent.md) | `100%` | The largest share of its strength a target may have left for an Abductor weapon to take it. | Ares |
| [`Abductor.Anim`](../manual/content/keys/abductor.anim.md) | `none` | The animation an Abductor weapon plays where it takes its target from. | Ares |
| [`Abductor.ChangeOwner`](../manual/content/keys/abductor.changeowner.md) | `no` | With yes, an object an Abductor weapon takes aboard changes to the firer's house. | Ares |
| [`Abductor.MaxHealth`](../manual/content/keys/abductor.maxhealth.md) | 0, which sets no limit | The most strength a target may have left to be taken aboard by an Abductor weapon. | Ares |
| [`Abductor.Temporal`](../manual/content/keys/abductor.temporal.md) | `no` | Makes an Abductor weapon with a Temporal warhead take its target aboard when the warp finishes. | Ares |
| [`Ammo`](../manual/content/keys/ammo--weapontype.md) | `1` | The rounds an object holds, or the rounds one shot of a weapon uses. | Ares |
| [`ApplyDamage`](../manual/content/keys/applydamage--weapontype.md) | no for a weapon with IsSonic=yes or UseFireParticles=yes, otherwise yes | Whether the weapon's shots carry its Damage. | Ares |
| [`AreaFire.Target`](../manual/content/keys/areafire.target.md) | `base` | Where an AreaFire weapon's shots land: the firer's cell, the firer itself, or a random cell in range. | Phobos |
| [`AttachEffect.AttachTypes`](../manual/content/keys/attacheffect.attachtypes--weapontype.md) | `none` | Phobos attached effect types the weapon puts on the object it is fired at. | Phobos |
| [`AttachEffect.CheckOnFirer`](../manual/content/keys/attacheffect.checkonfirer.md) | `no` | With yes, the weapon's required and disallowed effect tests look at the firer instead of the target. | Phobos |
| [`AttachEffect.CumulativeRefreshAll`](../manual/content/keys/attacheffect.cumulativerefreshall--weapontype.md) | `no` | With yes, a cumulative effect at its limit restarts every matching instance. | Phobos |
| [`AttachEffect.CumulativeRefreshAll.OnAttach`](../manual/content/keys/attacheffect.cumulativerefreshall.onattach--weapontype.md) | `no` | With yes, adding an instance of a cumulative effect also restarts the matching ones. | Phobos |
| [`AttachEffect.CumulativeRefreshSameSourceOnly`](../manual/content/keys/attacheffect.cumulativerefreshsamesourceonly--weapontype.md) | `yes` | Whether only instances from the same firer and weapon count as matching when a cumulative effect restarts. | Phobos |
| [`AttachEffect.CumulativeRemoveMaxCounts`](../manual/content/keys/attacheffect.cumulativeremovemaxcounts--weapontype.md) | `none` | For each removed cumulative type, the most instances the weapon removes. | Phobos |
| [`AttachEffect.CumulativeRemoveMinCounts`](../manual/content/keys/attacheffect.cumulativeremovemincounts--weapontype.md) | `none` | For each removed cumulative type, the fewest working instances there must be for the weapon to remove any. | Phobos |
| [`AttachEffect.CumulativeSourceMaxCount`](../manual/content/keys/attacheffect.cumulativesourcemaxcount--weapontype.md) | `-1` | The most instances of a cumulative effect the object can hold from this weapon and the same firer. | Phobos |
| [`AttachEffect.Disallowed.Any`](../manual/content/keys/attacheffect.disallowed.any.md) | `yes` | With yes, any one of the weapon's disallowed effect types stops it; with no, only all of them together do. | Phobos |
| [`AttachEffect.Disallowed.Houses`](../manual/content/keys/attacheffect.disallowed.houses.md) | `all` | The houses whose effects count for the weapon's disallowed effect tests, judged from the firer's owner toward each effect's invoker. | Phobos |
| [`AttachEffect.DisallowedGroups`](../manual/content/keys/attacheffect.disallowedgroups.md) | `none` | Attached effect groups whose types keep the weapon from firing when its target, or with CheckOnFirer its firer, has them. | Phobos |
| [`AttachEffect.DisallowedMaxCounts`](../manual/content/keys/attacheffect.disallowedmaxcounts.md) | `none` | The most working instances of each cumulative DisallowedTypes type that count as having it, one entry for each type. | Phobos |
| [`AttachEffect.DisallowedMinCounts`](../manual/content/keys/attacheffect.disallowedmincounts.md) | `none` | The fewest working instances of each cumulative DisallowedTypes type that count as having it, one entry for each type. | Phobos |
| [`AttachEffect.DisallowedTypes`](../manual/content/keys/attacheffect.disallowedtypes.md) | `none` | Phobos attached effect types that keep the weapon from firing when its target, or with CheckOnFirer its firer, has them. | Phobos |
| [`AttachEffect.DurationOverrides`](../manual/content/keys/attacheffect.durationoverrides--weapontype.md) | `none` | Durations that replace the Duration of the effects the weapon attaches, one for each. | Phobos |
| [`AttachEffect.IgnoreFromSameSource`](../manual/content/keys/attacheffect.ignorefromsamesource.md) | `no` | With yes, effects that this firer attached with this weapon's warhead do not count for the weapon's effect tests. | Phobos |
| [`AttachEffect.RemoveGroups`](../manual/content/keys/attacheffect.removegroups--weapontype.md) | `none` | Groups of Phobos attached effect types the weapon removes from the object. | Phobos |
| [`AttachEffect.RemoveTypes`](../manual/content/keys/attacheffect.removetypes--weapontype.md) | `none` | Phobos attached effect types the weapon removes from the object. | Phobos |
| [`AttachEffect.ReplaceLongerDuration`](../manual/content/keys/attacheffect.replacelongerduration--weapontype.md) | [General] AttachEffect.ReplaceLongerDuration, which is no by default | With yes, attaching an effect again restarts it even when it has more time left than the new duration. | Phobos |
| [`AttachEffect.Required.Any`](../manual/content/keys/attacheffect.required.any.md) | `no` | With yes, one of the weapon's required effect types is enough; with no, it needs them all. | Phobos |
| [`AttachEffect.Required.Houses`](../manual/content/keys/attacheffect.required.houses.md) | `all` | The houses whose effects count for the weapon's required effect tests, judged from the firer's owner toward each effect's invoker. | Phobos |
| [`AttachEffect.RequiredGroups`](../manual/content/keys/attacheffect.requiredgroups.md) | `none` | Attached effect groups whose types the weapon's target, or with CheckOnFirer its firer, must have for the weapon to fire. | Phobos |
| [`AttachEffect.RequiredMaxCounts`](../manual/content/keys/attacheffect.requiredmaxcounts.md) | `none` | The most working instances of each cumulative RequiredTypes type that count as having it, one entry for each type. | Phobos |
| [`AttachEffect.RequiredMinCounts`](../manual/content/keys/attacheffect.requiredmincounts.md) | `none` | The fewest working instances of each cumulative RequiredTypes type that count as having it, one entry for each type. | Phobos |
| [`AttachEffect.RequiredTypes`](../manual/content/keys/attacheffect.requiredtypes.md) | `none` | Phobos attached effect types that the weapon's target, or with CheckOnFirer its firer, must have for the weapon to fire. | Phobos |
| [`AttachEffect.SameSourceOnly`](../manual/content/keys/attacheffect.samesourceonly.md) | `no` | With yes, only effects that this firer attached with this weapon's warhead count for the weapon's effect tests. | Phobos |
| [`AttackCursorOnFriendlies`](../manual/content/keys/attackcursoronfriendlies--weapontype.md) | The key of the object that fires applies | Whether the attack cursor shows over friendly objects. | Phobos |
| [`AttackFriendlies`](../manual/content/keys/attackfriendlies--weapontype.md) | The key of the object that fires applies | Whether friendly objects may be attacked and chosen as targets. | Phobos |
| [`AttackNoThreatBuildings`](../manual/content/keys/attacknothreatbuildings--weapontype.md) | A structure that is no threat is attacked as without the key | Lets shooters attack buildings that pose no threat. | Phobos |
| [`Beam.Amplitude`](../manual/content/keys/beam.amplitude--weapontype.md) | 40 for a beam, and a random 100 to 500 for each arc of an eruption | How high the radiation beam of this weapon arches. | Ares |
| [`Beam.Color`](../manual/content/keys/beam.color.md) | `ChronoBeamColor` for a weapon whose warhead is `Temporal=yes`, otherwise `RadColor` | The colour of the radiation beam of this weapon. | Ares, Phobos |
| [`Beam.Duration`](../manual/content/keys/beam.duration--weapontype.md) | 15 frames for a beam, and a random 5 to 20 frames for each arc of an eruption | How many frames the radiation beam of this weapon shows. | Ares |
| [`Beam.IsHouseColor`](../manual/content/keys/beam.ishousecolor.md) | `no` | With yes, this weapon's radiation beam is drawn in the firer's house colour. | Ares |
| [`Bolt.Color1`](../manual/content/keys/bolt.color1.md) | Depends; see the page | The colour of the first strand of this weapon's electric bolt. | Ares, Phobos |
| [`Bolt.Color2`](../manual/content/keys/bolt.color2.md) | Depends; see the page | The colour of the second strand of this weapon's electric bolt. | Ares, Phobos |
| [`Bolt.Color3`](../manual/content/keys/bolt.color3.md) | The palette colour: the third strand uses colour 15 of the palette | The colour of the third strand of this weapon's electric bolt. | Ares, Phobos |
| [`Bolt.FollowFLH`](../manual/content/keys/bolt.followflh--weapontype.md) | Yes for a vehicle that fires, otherwise no | Whether the bolt source follows the firer FLH every frame. | Phobos |
| [`Bolt.ParticleSystem`](../manual/content/keys/bolt.particlesystem.md) | `[CombatDamage]` `DefaultSparkSystem` | The particle system an electric bolt of this weapon starts at its target end. | Ares |
| [`Burst.Delays`](../manual/content/keys/burst.delays--weapontype.md) | no delays (the stock wait applies) | The wait in frames after each shot of this weapon's burst, for any firer except an aircraft. | Phobos |
| [`CanTarget`](../manual/content/keys/cantarget--weapontype.md) | `all` | The kinds of target this weapon may fire at. | Phobos |
| [`CanTargetHouses`](../manual/content/keys/cantargethouses--weapontype.md) | `all` | Whose objects this weapon may fire at, as seen from the firer's owner. | Phobos |
| [`Cursor.Attack`](../manual/content/keys/cursor.attack--weapontype.md) | the stock attack cursor | The cursor shown when the weapon can attack a target in range. | Ares |
| [`Cursor.AttackOutOfRange`](../manual/content/keys/cursor.attackoutofrange--weapontype.md) | the stock out-of-range attack cursor | The cursor shown when the weapon can attack a target it has to move to reach. | Ares |
| [`DelayedFire.Duration`](../manual/content/keys/delayedfire.duration--weapontype.md) | `none` | Delays each shot by a fixed or random number of frames after firing starts. | Phobos |
| [`Emissive`](../manual/content/keys/emissive--weapontype.md) | Computed; see the page | `Emissive` on a weapon sets the strength of the beam or electric bolt the weapon draws. | OpenYR |
| [`ExtendedAnimFacings`](../manual/content/keys/extendedanimfacings.md) | `no` | Lets a weapon's 16-, 32- or 64-entry Anim list pick its entry by the direction of the shot. | OpenYR |
| [`ExtraWarheads`](../manual/content/keys/extrawarheads.md) | `none` | Warheads that go off after this weapon's own, where its projectile bursts. | Phobos |
| [`ExtraWarheads.DamageOverrides`](../manual/content/keys/extrawarheads.damageoverrides.md) | the weapon's Damage for every warhead | The damage each of this weapon's ExtraWarheads deals, in the same order. | Phobos |
| [`ExtraWarheads.DetonationChances`](../manual/content/keys/extrawarheads.detonationchances.md) | every warhead always goes off | The chance that each of this weapon's ExtraWarheads goes off, in the same order. | Phobos |
| [`ExtraWarheads.FullDetonation`](../manual/content/keys/extrawarheads.fulldetonation.md) | yes for every warhead | Whether each of this weapon's ExtraWarheads goes off fully, with its animation, or deals only its blast damage. | Phobos |
| [`ExtraWarheads.RandomWeights`](../manual/content/keys/extrawarheads.randomweights.md) | `none` | The weights by which a roll of ExtraWarheads.RollChances picks one of this weapon's ExtraWarheads. | Phobos |
| [`ExtraWarheads.RollChances`](../manual/content/keys/extrawarheads.rollchances.md) | none: every listed warhead goes off | Random rolls that each pick one of this weapon's ExtraWarheads instead of setting them all off. | Phobos |
| [`IsDetachedRailgun`](../manual/content/keys/isdetachedrailgun.md) | `no` | Makes a weapon fire the railgun beam of IsRailgun without waiting for the previous beam to fade. | Ares |
| [`IsSingleColor`](../manual/content/keys/issinglecolor--weapontype.md) | `no` | With yes, this weapon's laser is drawn as a thick beam of parallel lines in its own inner color. | Phobos |
| [`IvanBomb.AttachSound`](../manual/content/keys/ivanbomb.attachsound.md) | `BombAttachSound` from `[AudioVisual]` | The sound played when a bomb this weapon plants is attached. | Ares |
| [`IvanBomb.CanDetonateDeathBomb`](../manual/content/keys/ivanbomb.candetonatedeathbomb.md) | `CanDetonateDeathBomb` from `[CombatDamage]` | Whether the player can set off a death bomb this weapon plants by hand. | Ares |
| [`IvanBomb.CanDetonateTimeBomb`](../manual/content/keys/ivanbomb.candetonatetimebomb.md) | `CanDetonateTimeBomb` from `[CombatDamage]` | Whether the player can set off a bomb this weapon plants by hand. | Ares |
| [`IvanBomb.Damage`](../manual/content/keys/ivanbomb.damage.md) | `IvanDamage` from `[CombatDamage]` | The damage a bomb this weapon plants deals when it goes off. | Ares |
| [`IvanBomb.DeathBomb`](../manual/content/keys/ivanbomb.deathbomb.md) | `no` | With yes, a bomb this weapon plants on an enemy is a death bomb, which has no timer. | Ares |
| [`IvanBomb.DeathBombOnAllies`](../manual/content/keys/ivanbomb.deathbombonallies.md) | `no` | With yes, a bomb this weapon plants on its own side or an ally is a death bomb, which has no timer. | Ares |
| [`IvanBomb.Delay`](../manual/content/keys/ivanbomb.delay.md) | `IvanTimedDelay` from `[CombatDamage]` | The frames before a bomb this weapon plants goes off. | Ares |
| [`IvanBomb.DestroysBridges`](../manual/content/keys/ivanbomb.destroysbridges.md) | `yes` | Whether a bomb this weapon plants on a bridge repair hut destroys the bridge. | Ares |
| [`IvanBomb.Detachable`](../manual/content/keys/ivanbomb.detachable.md) | `yes` | Whether a bomb this weapon plants can be removed by a bomb disarming weapon. | Ares |
| [`IvanBomb.DetonateOnSell`](../manual/content/keys/ivanbomb.detonateonsell.md) | no, so selling the structure removes the bomb; yes in Ares rules | Whether a bomb this weapon plants goes off when the structure carrying it is sold. | Ares |
| [`IvanBomb.FlickerRate`](../manual/content/keys/ivanbomb.flickerrate.md) | [CombatDamage] IvanIconFlickerRate | How many frames each of the two flicker images of this weapon's bomb icon shows. | Ares |
| [`IvanBomb.Image`](../manual/content/keys/ivanbomb.image.md) | ``BOMBCURS`` | The icon file shown over an object carrying a bomb this weapon planted. | Ares |
| [`IvanBomb.TickingSound`](../manual/content/keys/ivanbomb.tickingsound.md) | `BombTickingSound` from `[AudioVisual]` | The sound a bomb this weapon plants makes while it counts down. | Ares |
| [`IvanBomb.Warhead`](../manual/content/keys/ivanbomb.warhead.md) | `IvanWarhead` from `[CombatDamage]` | The warhead a bomb this weapon plants goes off with. | Ares |
| [`LaserThickness`](../manual/content/keys/laserthickness--weapontype.md) | 1, the stock single line | The width in pixels of the laser this weapon draws. | Ares |
| [`ProjectileRange.ApplyModifiers`](../manual/content/keys/projectilerange.applymodifiers--weapontype.md) | The value of this key for all types applies | Range multipliers and extra range of the firer also change ProjectileRange. | Phobos |
| [`RadType`](../manual/content/keys/radtype.md) | `Radiation`, the keys of `[Radiation]` | The kind of radiation the weapon leaves. | Phobos |
| [`ROF.RandomDelay`](../manual/content/keys/rof.randomdelay--weapontype.md) | The value of this key for all types applies | Range of random frames added to ROF, global and per weapon. | Phobos |
| [`Strafing`](../manual/content/keys/strafing--weapontype.md) | Yes for a projectile that flies straight on from the aircraft, otherwise no | Enables or disables strafing runs for the aircraft weapon. | Phobos |
| [`Strafing.EndDelay`](../manual/content/keys/strafing.enddelay--weapontype.md) | A delay that follows from the speed of the aircraft and the rate of fire | Overrides the delay after the last strafing shot before the next run or return. | Phobos |
| [`Strafing.Shots`](../manual/content/keys/strafing.shots--weapontype.md) | `5` | How many shots an aircraft fires with this weapon in one strafing run. | Phobos |
| [`TurretRecoil.Suppress`](../manual/content/keys/turretrecoil.suppress.md) | `no` | Whether the barrel stays still when this weapon fires. | Phobos |
| [`Wave.Color`](../manual/content/keys/wave.color--weapontype.md) | Computed; see the page | What a wave of this weapon adds to the colour of the pixels it covers. | Ares |
| [`Wave.Intensity`](../manual/content/keys/wave.intensity--weapontype.md) | The stock intensity of the kind of wave | What share of its own colour a wave of this weapon adds to each pixel it covers. | Ares |
| [`Wave.IsBigLaser`](../manual/content/keys/wave.isbiglaser--weapontype.md) | `no` | With yes, each shot of this weapon draws the narrower of the two Ares laser waves. | Ares |
| [`Wave.IsHouseColor`](../manual/content/keys/wave.ishousecolor.md) | `no` | With yes, a wave of this weapon adds the firer's house colour to the pixels it covers. | Ares |
| [`Wave.IsLaser`](../manual/content/keys/wave.islaser--weapontype.md) | `no` | With yes, each shot of this weapon draws a straight, see-through laser band from the firer to the target. | Ares |
| [`Wave.ReverseAgainstAircraft`](../manual/content/keys/wave.reverseagainstaircraft--weapontype.md) | `no` | Draws the wave from an aircraft back to the firer. | Ares |
| [`Wave.ReverseAgainstBuildings`](../manual/content/keys/wave.reverseagainstbuildings--weapontype.md) | `no` | Draws the wave from a structure back to the firer. | Ares |
| [`Wave.ReverseAgainstInfantry`](../manual/content/keys/wave.reverseagainstinfantry--weapontype.md) | `no` | Draws the wave from a soldier back to the firer. | Ares |
| [`Wave.ReverseAgainstOthers`](../manual/content/keys/wave.reverseagainstothers--weapontype.md) | `no` | Draws the wave from any other target, such as a tree or a bare cell back to the firer. | Ares |
| [`Wave.ReverseAgainstVehicles`](../manual/content/keys/wave.reverseagainstvehicles--weapontype.md) | no, except yes for a weapon with IsMagBeam=yes | Draws the wave from a vehicle back to the firer. | Ares |

### [AI]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AdvancedAIOrders`](../manual/content/keys/advancedaiorders.md) | `40` | Orders that an advanced computer player may give its army each second. | OpenYR |
| [`AIAutoDeployMCV`](../manual/content/keys/aiautodeploymcv.md) | `yes` | Whether a computer player with a construction yard unfolds further construction vehicles on its own. | Phobos |
| [`AIBiasSpawnCell`](../manual/content/keys/aibiasspawncell.md) | `no` | Whether the base of a computer player with several construction yards centers on the one nearest its start position. | Phobos |
| [`AICleanWallNode`](../manual/content/keys/aicleanwallnode.md) | `no` | Whether computer players give up planned walls that protect nothing. | Phobos |
| [`AIForbidConYard`](../manual/content/keys/aiforbidconyard.md) | `no` | Whether computer players cannot place construction yards. | Phobos |
| [`AINodeWallsOnly`](../manual/content/keys/ainodewallsonly.md) | `no` | Whether the walls of computer players grow only where their base plan has wall. | Phobos |
| [`AIPlacementSearchFailures`](../manual/content/keys/aiplacementsearchfailures--global-rules.md) | `3` | The number of times the placement search may find no place for a computer house's structure before its base node is removed from the plan, or passed over in a campaign. | OpenYR |
| [`AISetBaseCenter`](../manual/content/keys/aisetbasecenter.md) | `yes` | Whether a further construction yard of a computer player becomes the center of its base. | Phobos |
| [`EnablePowerSurplus`](../manual/content/keys/enablepowersurplus--global-rules.md) | `no` | Makes a computer player plan for [AI] PowerSurplus more power than it drains. | Phobos |
| [`FireSaleKeepThreshold`](../manual/content/keys/firesalekeepthreshold.md) | `8` | How strong a house must be for a Short Game fire sale to leave one structure standing. | OpenTS |
| [`FireSaleStructureWeight`](../manual/content/keys/firesalestructureweight.md) | `2` | What each structure adds to a house's forces when a Short Game fire sale decides whether to keep one. | OpenTS |
| [`PowerSurplus.ScaleToDrainAmount`](../manual/content/keys/powersurplus.scaletodrainamount--global-rules.md) | `0` | PowerSurplus counts for each such amount of drain. | Phobos |

### [AudioVisual]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AircraftDockingDir.DefaultToPoseDir`](../manual/content/keys/aircraftdockingdir.defaulttoposedir--global-rules.md) | no, it faces the way its dock does | Whether an aircraft on a dock without AircraftDockingDir faces `PoseDir`. | Phobos |
| [`AircraftLevelLightMultiplier`](../manual/content/keys/aircraftlevellightmultiplier--global-rules.md) | `1.0` | Scales level lighting applied to aircraft. | Phobos |
| [`AirShadowBaseScale`](../manual/content/keys/airshadowbasescale.md) | `0.5` with `PhobosRules=yes`, otherwise `1.0` | The size of the shadow of a `ConsideredAircraft=yes` voxel. | Phobos |
| [`AirstrikeLineColor`](../manual/content/keys/airstrikelinecolor--global-rules.md) | `255,0,0` | The default of `AirstrikeLineColor` for the types that do not set it. | Phobos |
| [`AirstrikeRechargeCue`](../manual/content/keys/airstrikerechargecue--global-rules.md) | auto, so the player decides | Turns the airstrike recharge cue on or off for every player. | OpenYR |
| [`Anim.ShouldUseCellDrawer`](../manual/content/keys/anim.shouldusecelldrawer--global-rules.md) | `yes` | Default for the AnimType flag ShouldUseCellDrawer. | Phobos |
| [`AnimationFires`](../manual/content/keys/animationfires.md) | `no` | Whether Flamer and Scorch animations, and damaged or destroyed structures, light SmallFire and LargeFire fires. | OpenYR |
| [`AnimRemapDefaultColorScheme`](../manual/content/keys/animremapdefaultcolorscheme--global-rules.md) | The first color scheme of [Colors] | Color scheme, a name from the [Colors] list, used for an AltPalette=yes animation that has no owner and for a Voxel=yes projectile image that cannot remap properly. | Phobos |
| [`BlockedPlacementCross`](../manual/content/keys/blockedplacementcross--global-rules.md) | auto, so the player decides | Turns the cross over blocked placement cells on or off for every player. | OpenYR |
| [`BodyFrameFromIdle`](../manual/content/keys/bodyframefromidle.md) | `yes` | Whether a structure whose body animation reaches the shadow frames draws its idle body frame instead. | OpenYR |
| [`BountyDisplay`](../manual/content/keys/bountydisplay.md) | `no` | Whether bounty payments are shown over the destroyed object, for destroyers that do not set Bounty.Display. | Ares |
| [`CloakAnims`](../manual/content/keys/cloakanims--global-rules.md) | `none` | The value of `CloakAnims` for all that do not set it. | Phobos |
| [`ColorAddUse8BitRGB`](../manual/content/keys/coloradduse8bitrgb--global-rules.md) | `no` | Reads ColorAdd values as 8-bit RGB. | Phobos |
| [`CombatAlert`](../manual/content/keys/combatalert--global-rules.md) | `no` | Turns combat alerts on for the whole game. | Phobos |
| [`CombatAlert.Default`](../manual/content/keys/combatalert.default.md) | yes, except for Insignificant and Spawned types | Whether combat alerts are on for object types that do not say. | Phobos |
| [`CombatAlert.IgnoreBuilding`](../manual/content/keys/combatalert.ignorebuilding.md) | `yes` | With yes, structures raise no combat alerts. | Phobos |
| [`CombatAlert.Interval`](../manual/content/keys/combatalert.interval.md) | `150` | The frames the player's house waits between combat alerts. | Phobos |
| [`CombatAlert.MakeAVoice`](../manual/content/keys/combatalert.makeavoice.md) | `yes` | With no, combat alerts raise the radar event only. | Phobos |
| [`CombatAlert.SuppressIfAllyDamage`](../manual/content/keys/combatalert.suppressifallydamage.md) | `yes` | With yes, damage from an allied house raises no combat alert. | Phobos |
| [`CombatAlert.SuppressIfInScreen`](../manual/content/keys/combatalert.suppressifinscreen.md) | `yes` | With yes, no combat alert comes for an object that is on the screen. | Phobos |
| [`CombatAlert.UseAttackVoice`](../manual/content/keys/combatalert.useattackvoice--global-rules.md) | `yes` | Whether a combat alert plays the object's attack voice, when its type does not say. | Phobos |
| [`CombatAlert.UseEVA`](../manual/content/keys/combatalert.useeva--global-rules.md) | `yes` | Whether a combat alert speaks an EVA line when no voice played, for types that do not say. | Phobos |
| [`CombatAlert.UseFeedbackVoice`](../manual/content/keys/combatalert.usefeedbackvoice--global-rules.md) | `yes` | Whether a combat alert plays the object's feedback voice, when its type does not say. | Phobos |
| [`CombatLightDetailLevel`](../manual/content/keys/combatlightdetaillevel--global-rules.md) | `1` | The lowest detail level at which the flash of the warhead shows. | Phobos |
| [`CombatLightDetailLevel.CheckColored`](../manual/content/keys/combatlightdetaillevel.checkcolored--global-rules.md) | `no` | Whether `CombatLightDetailLevel` also counts for the flash of warheads that set `CLDisableRed`, `CLDisableGreen` or `CLDisableBlue`. | Phobos |
| [`DecloakAnims`](../manual/content/keys/decloakanims--global-rules.md) | `none` | The value of `DecloakAnims` for all that do not set it. | Phobos |
| [`DecloakSound`](../manual/content/keys/decloaksound--global-rules.md) | [AudioVisual] CloakSound | The sound played at an object's position as it starts to reappear from cloaking. | Ares |
| [`DefaultLandingAnim`](../manual/content/keys/defaultlandinganim.md) | `none` | The default of `LandingAnim` for all aircraft. | Phobos |
| [`DefaultLandingAnim.Carryall`](../manual/content/keys/defaultlandinganim.carryall.md) | `DefaultLandingAnim` | The default of `LandingAnim` for a Carryall. | Phobos |
| [`DefaultLandingAnim.Dropship`](../manual/content/keys/defaultlandinganim.dropship.md) | `DefaultLandingAnim` | The default of `LandingAnim` for dropships. | Phobos |
| [`DisplayCreditsDelay`](../manual/content/keys/displaycreditsdelay--global-rules.md) | 0.02, about 18 game frames | The minutes between the floating cash texts of one structure. | Ares |
| [`DisplayIncome.AllowAI`](../manual/content/keys/displayincome.allowai--global-rules.md) | `yes` | Whether income text also shows for computer players' structures. | Phobos |
| [`DisplayIncome.Delay`](../manual/content/keys/displayincome.delay--global-rules.md) | `15` | The frames over which a structure's income is added up into one text, for building types that do not set DisplayIncome.Delay. | Phobos |
| [`DrainMoneyDisplay.OnTarget`](../manual/content/keys/drainmoneydisplay.ontarget--global-rules.md) | `no` | Whether a drain shows its credit text over the drained structure as well, for drainer types that do not set DrainMoneyDisplay.OnTarget. | Phobos |
| [`DrainMoneyDisplay.OnTarget.UseDisplayIncome`](../manual/content/keys/drainmoneydisplay.ontarget.usedisplayincome--global-rules.md) | `yes` | Whether the text over a drained structure follows that structure type's DisplayIncome.Houses and DisplayIncome.Offset, for drainer types that do not set it. | Phobos |
| [`DrawInsignia.AdjustPos.Buildings`](../manual/content/keys/drawinsignia.adjustpos.buildings.md) | the place the game gives it | The place of the rank insignia of a structure, in pixels from the middle of the object. | Phobos |
| [`DrawInsignia.AdjustPos.BuildingsAnchor`](../manual/content/keys/drawinsignia.adjustpos.buildingsanchor.md) | `none` | The corner of the box of a structure that `DrawInsignia.AdjustPos.Buildings` counts from: `Top`, `LeftTop`, `LeftBottom`, `Bottom`, `RightBottom` or `RightTop`. | Phobos |
| [`DrawInsignia.AdjustPos.Infantry`](../manual/content/keys/drawinsignia.adjustpos.infantry.md) | the place the game gives it | The place of the rank insignia of a soldier, in pixels from the middle of the object. | Phobos |
| [`DrawInsignia.AdjustPos.Units`](../manual/content/keys/drawinsignia.adjustpos.units.md) | the place the game gives it | The place of the rank insignia of a vehicle or an aircraft, in pixels from the middle of the object. | Phobos |
| [`DrawInsignia.OnlyOnSelected`](../manual/content/keys/drawinsignia.onlyonselected.md) | `no` | Whether only selected objects show their rank. | Phobos |
| [`DrawInsignia.UsePixelSelectionBracketDelta`](../manual/content/keys/drawinsignia.usepixelselectionbracketdelta.md) | `no` | Whether the insignia moves with `PixelSelectionBracketDelta` of the type. | Phobos |
| [`DrawTurretShadow`](../manual/content/keys/drawturretshadow.md) | `no` | Whether the turrets of voxel vehicles have shadows. | Phobos |
| [`DriveLocomotorMakesWake`](../manual/content/keys/drivelocomotormakeswake.md) | `yes` | Whether units that drive leave a wake on water. | Phobos |
| [`EffectsOverBuildings`](../manual/content/keys/effectsoverbuildings--global-rules.md) | auto, so the player decides | Draws effects on a building in full, or cut as in the original game, for every player. | OpenYR |
| [`FlyNoWobbles`](../manual/content/keys/flynowobbles--global-rules.md) | `no` | The default of `FlyNoWobbles` for the types that do not set it. | Phobos |
| [`ForceShield.ExtraTintIntensity`](../manual/content/keys/forceshield.extratintintensity--global-rules.md) | `0.0` | Extra tint intensity applied to objects under a force shield. | Phobos |
| [`HeightShadowScaling`](../manual/content/keys/heightshadowscaling.md) | `no` | Whether the shadow of a voxel in the air gets smaller with its height. | Phobos |
| [`HeightShadowScaling.MinScale`](../manual/content/keys/heightshadowscaling.minscale.md) | `0.0` | The smallest size of a shadow with `HeightShadowScaling=yes`. | Phobos |
| [`HoverLocomotionClassMakesWake`](../manual/content/keys/hoverlocomotionclassmakeswake.md) | `yes` | Another name for `HoverLocomotorMakesWake`, whether units that hover leave a wake on water. | Phobos |
| [`HoverLocomotorMakesWake`](../manual/content/keys/hoverlocomotormakeswake.md) | `yes` | Whether units that hover leave a wake on water. | Phobos |
| [`InfantryElectrocuted`](../manual/content/keys/infantryelectrocuted.md) | Inherited; see the page | The animation left where a warhead with InfDeath=5 kills an infantryman. | Ares |
| [`IronCurtain.ExtraTintIntensity`](../manual/content/keys/ironcurtain.extratintintensity--global-rules.md) | `0.0` | Extra tint intensity applied to objects under the Iron Curtain. | Phobos |
| [`IronCurtainFlash`](../manual/content/keys/ironcurtainflash--global-rules.md) | `yes` | Whether a hit on an Iron Curtained or force-shielded object makes a flash over it. | Ares |
| [`JumpjetLevelLightMultiplier`](../manual/content/keys/jumpjetlevellightmultiplier--global-rules.md) | `0.0` | Scales level lighting applied to jumpjets. | Phobos |
| [`JumpjetTilt`](../manual/content/keys/jumpjettilt--global-rules.md) | `no` | The default of `JumpjetTilt` for the types that do not set it. | Phobos |
| [`JumpjetTilt.ForwardAccelFactor`](../manual/content/keys/jumpjettilt.forwardaccelfactor--global-rules.md) | `1.0` | The default of `JumpjetTilt.ForwardAccelFactor` for the types that do not set it. | Phobos |
| [`JumpjetTilt.ForwardSpeedFactor`](../manual/content/keys/jumpjettilt.forwardspeedfactor--global-rules.md) | `1.0` | The default of `JumpjetTilt.ForwardSpeedFactor` for the types that do not set it. | Phobos |
| [`JumpjetTilt.SidewaysRotationFactor`](../manual/content/keys/jumpjettilt.sidewaysrotationfactor--global-rules.md) | `1.0` | The default of `JumpjetTilt.SidewaysRotationFactor` for the types that do not set it. | Phobos |
| [`JumpjetTilt.SidewaysSpeedFactor`](../manual/content/keys/jumpjettilt.sidewaysspeedfactor--global-rules.md) | `1.0` | The default of `JumpjetTilt.SidewaysSpeedFactor` for the types that do not set it. | Phobos |
| [`KeepMoviesPlaying`](../manual/content/keys/keepmoviesplaying--global-rules.md) | auto, so the player decides | Keeps movies playing, or pauses them, when the game window loses focus, for every player. | OpenYR |
| [`LightFlashAlphaImageDetailLevel`](../manual/content/keys/lightflashalphaimagedetaillevel--global-rules.md) | `0` | Detail level below which light-flash alpha images are not created. | Phobos |
| [`MindControl.Permanent.ReplaceSilent`](../manual/content/keys/mindcontrol.permanent.replacesilent.md) | `no` | With yes, a permanent capture that takes an object from a conventional controller plays no release sound. | Phobos |
| [`NoAlphaImageOnBuildup`](../manual/content/keys/noalphaimageonbuildup--global-rules.md) | `no` | Whether structures show their `AlphaImage` only once they are built. | Phobos |
| [`Parasite.GrappleAnim`](../manual/content/keys/parasite.grappleanim--global-rules.md) | ``SQDG`` | The animation of a naval parasite that holds a ship. | Phobos |
| [`Pips.Ammo.Buildings.Size`](../manual/content/keys/pips.ammo.buildings.size.md) | `4,2` | The step in pixels from one to the next of the ammunition pips of a structure. | Phobos |
| [`Pips.Ammo.Size`](../manual/content/keys/pips.ammo.size.md) | `4,0` | The step in pixels from one to the next of the ammunition pips of a unit. | Phobos |
| [`Pips.Generic.Buildings.Size`](../manual/content/keys/pips.generic.buildings.size.md) | `4,2` | The step in pixels from one to the next of the pips of a structure. | Phobos |
| [`Pips.Generic.Size`](../manual/content/keys/pips.generic.size.md) | `4,0` | The step in pixels from one to the next of the pips of a unit. | Phobos |
| [`Pips.Shield`](../manual/content/keys/pips.shield--global-rules.md) | frame 16 | The pips.shp frames of a shield strength bar on an object that is not a building, for shield types that do not say. | Phobos |
| [`Pips.Shield.Background`](../manual/content/keys/pips.shield.background--global-rules.md) | `PIPBRD.SHP` | The SHP file drawn behind a shield strength bar, for shield types that do not say. | Phobos |
| [`Pips.Shield.Building`](../manual/content/keys/pips.shield.building--global-rules.md) | frame 5 | The pips.shp frames of a shield strength bar beside a structure, for shield types that do not say. | Phobos |
| [`Pips.Shield.Building.Empty`](../manual/content/keys/pips.shield.building.empty--global-rules.md) | `0` | The pips.shp frame of an empty shield pip beside a structure, for shield types that do not say. | Phobos |
| [`Pips.Tiberiums.DisplayOrder`](../manual/content/keys/pips.tiberiums.displayorder.md) | as the game draws them, and `0,2,3,1` with `PhobosRules=yes` | The order of the kinds of ore in a row of pips. | Phobos |
| [`Pips.Tiberiums.EmptyFrame`](../manual/content/keys/pips.tiberiums.emptyframe.md) | `0` | The frame of an ore pip that is empty. | Phobos |
| [`Pips.Tiberiums.Frames`](../manual/content/keys/pips.tiberiums.frames.md) | `2`, and `5` for gems | The frame of the pips of each kind of ore. | Phobos |
| [`Pips.Tiberiums.WeedEmptyFrame`](../manual/content/keys/pips.tiberiums.weedemptyframe.md) | `0` | The frame of an empty weed pip. | Phobos |
| [`Pips.Tiberiums.WeedFrame`](../manual/content/keys/pips.tiberiums.weedframe.md) | `1` | The frame of a pip with weeds. | Phobos |
| [`PoseDir.Field`](../manual/content/keys/posedir.field--global-rules.md) | `0` | Default facing for aircraft landing in the field. | Phobos |
| [`PoseDir.Production`](../manual/content/keys/posedir.production--global-rules.md) | `0` | Default facing for newly produced aircraft. | Phobos |
| [`Promote.EliteAnimation`](../manual/content/keys/promote.eliteanimation--global-rules.md) | `none` | The value of `Promote.EliteAnimation` for all that do not set it. | Phobos |
| [`Promote.VeteranAnimation`](../manual/content/keys/promote.veterananimation--global-rules.md) | `none` | The value of `Promote.VeteranAnimation` for all that do not set it. | Phobos |
| [`RadialIndicatorVisibility`](../manual/content/keys/radialindicatorvisibility.md) | only the owner sees it | Which other players see a selected structure's radial indicator, as seen from the structure's owner. | Phobos |
| [`RemoveMindControl.Silent`](../manual/content/keys/removemindcontrol.silent--global-rules.md) | `no` | Whether a RemoveMindControl warhead frees objects without the release sound, for warheads that do not say. | Phobos |
| [`RevealHouses`](../manual/content/keys/revealhouses--global-rules.md) | the owner, and its allies with `AllyReveal` | The default of `RevealHouses` for the types that do not set it. | Phobos |
| [`Ring1Glow`](../manual/content/keys/ring1glow.md) | `no` | Whether an animation of type RING1 is drawn as an expanding glow on the ground instead of its shape. | OpenYR |
| [`Shield.ConditionRed`](../manual/content/keys/shield.conditionred--global-rules.md) | ConditionRed | The fraction of strength at or below which a shield counts as red, for shield types that do not say. | Phobos |
| [`Shield.ConditionYellow`](../manual/content/keys/shield.conditionyellow--global-rules.md) | ConditionYellow | The fraction of strength at or below which a shield counts as yellow, for shield types that do not say. | Phobos |
| [`ShipLocomotionClassMakesWake`](../manual/content/keys/shiplocomotionclassmakeswake.md) | `yes` | Another name for `ShipLocomotorMakesWake`, whether units that sail leave a wake on water. | Phobos |
| [`ShipLocomotorMakesWake`](../manual/content/keys/shiplocomotormakeswake.md) | `yes` | Whether ships leave a wake on water. | Phobos |
| [`StealthSpeakDelay`](../manual/content/keys/stealthspeakdelay.md) | `0` | Minutes the cloaked unit detected line waits before it may play again. | Ares |
| [`SubterraneanSpeakDelay`](../manual/content/keys/subterraneanspeakdelay.md) | `0` | Minutes the subterranean unit detected line waits before it may play again. | Ares |
| [`SuperWeaponSidebar.AllowByDefault`](../manual/content/keys/superweaponsidebar.allowbydefault.md) | `yes` | Whether a superweapon is listed in the superweapon sidebar when its own SuperWeaponSidebar.Allow does not say. | Phobos |
| [`TimerBlinkColorScheme`](../manual/content/keys/timerblinkcolorscheme--global-rules.md) | The timer blinks in gray | The color scheme a timer blinks in when it runs out. | Phobos |
| [`UseFixedVoxelLighting`](../manual/content/keys/usefixedvoxellighting--global-rules.md) | `no` | Uses a fixed light source for voxels. | Phobos |
| [`VeteranFlashTimer`](../manual/content/keys/veteranflashtimer.md) | `0` | How many frames an object flashes after it becomes a veteran. | Ares |
| [`VoxelLightSource`](../manual/content/keys/voxellightsource--global-rules.md) | The light of Yuri's Revenge stays | Sets the voxel light source direction. | Phobos |
| [`VoxelShadeScale`](../manual/content/keys/voxelshadescale--global-rules.md) | `16` | Sets how many palette shade rows a voxel's diffuse and highlight brightness spans. | OpenYR |
| [`VoxelSpecularFromView`](../manual/content/keys/voxelspecularfromview--global-rules.md) | `no` | Takes the viewer direction for the voxel highlight from the isometric view alone, not from the voxel's own transform. | OpenYR |
| [`VoxelSpecularStrength`](../manual/content/keys/voxelspecularstrength--global-rules.md) | `3` | Sets the strength of the highlight that units, aircraft and buildings drawn as voxels take from the viewer's direction. | OpenYR |
| [`WalkLocomotorMakesWake`](../manual/content/keys/walklocomotormakeswake.md) | `no` | Whether units that walk leave a wake on water. | Phobos |
| [`WarheadAnimZAdjust`](../manual/content/keys/warheadanimzadjust.md) | `-15` | The `ZAdjust` of the animations of warheads without an `AnimZAdjust`. | Phobos |
| [`WarheadParticleAlphaImageIsLightFlash`](../manual/content/keys/warheadparticlealphaimageislightflash--global-rules.md) | `no` | Treats alpha images of warhead particles as light flashes that players can hide. | Phobos |

### [Basic]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`RepairBaseNodes`](../manual/content/keys/repairbasenodes--global-rules.md) | `no` | Whether computer houses in a campaign repair the structures they build, for houses that do not say. | Phobos |

### [CombatDamage]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AdjacentWallDamage`](../manual/content/keys/adjacentwalldamage--global-rules.md) | `200` | Sets the damage that spreads to neighboring wall cells when a wall is hit. | Phobos |
| [`AffectsInvokerOnly.IgnoreInvokerState`](../manual/content/keys/affectsinvokeronly.ignoreinvokerstate--global-rules.md) | `yes` | Whether a warhead with `AffectsInvokerOnly` does nothing when no object fired it. | Phobos |
| [`Airburst.TargetAsSource.SkipHeight`](../manual/content/keys/airburst.targetassource.skipheight--global-rules.md) | `no` | Whether Airburst.TargetAsSource keeps the projectile's height, for projectiles that do not say. | Phobos |
| [`Airburst.UseCluster`](../manual/content/keys/airburst.usecluster--global-rules.md) | `no` | Whether Airburst projectiles fire at only Cluster cells, for projectiles that do not say. | Phobos |
| [`AirburstWeapon.ApplyFirepowerMult`](../manual/content/keys/airburstweapon.applyfirepowermult--global-rules.md) | `no` | Whether bomblets carry the firer's firepower, for projectiles that do not say. | Phobos |
| [`AlliedSolidTransparency`](../manual/content/keys/alliedsolidtransparency.md) | `no` | Lets SubjectToBuildings shots fly through solid buildings owned by the firer's allies. | Ares |
| [`AllowBerzerkOnAllies`](../manual/content/keys/allowberzerkonallies--global-rules.md) | `no` | Lets berzerk effects apply to allied units. | Phobos |
| [`AnimDamage.ApplyFirepowerMult`](../manual/content/keys/animdamage.applyfirepowermult.md) | `no` | The `Damage.ApplyFirepowerMult` of animations without their own. | Phobos |
| [`AnimDamage.DealtByInvoker`](../manual/content/keys/animdamage.dealtbyinvoker.md) | `no` | The `Damage.DealtByInvoker` of animations without their own. | Phobos |
| [`ApplyPerTargetEffectsOnDetonate`](../manual/content/keys/applypertargeteffectsondetonate--global-rules.md) | `yes` | Whether the effects on targets come when the projectile bursts. | Phobos |
| [`Arcing.AllowElevationInaccuracy`](../manual/content/keys/arcing.allowelevationinaccuracy--global-rules.md) | `yes` | The value of `Arcing.AllowElevationInaccuracy` for all that do not set it. | Phobos |
| [`AutoDeath.AllowLimboed`](../manual/content/keys/autodeath.allowlimboed--global-rules.md) | `yes` | Whether AutoDeath conditions are checked for passengers, for types that do not say. | Phobos |
| [`AutoDeath.TechnosDontExist.AllowLimboed`](../manual/content/keys/autodeath.technosdontexist.allowlimboed--global-rules.md) | `no` | Whether objects off the map count for AutoDeath.TechnosDontExist, for types that do not say. | Phobos |
| [`AutoDeath.TechnosExist.AllowLimboed`](../manual/content/keys/autodeath.technosexist.allowlimboed--global-rules.md) | `no` | Whether objects off the map count for AutoDeath.TechnosExist, for types that do not say. | Phobos |
| [`AutoRepel`](../manual/content/keys/autorepel.md) | `no` | With yes, a computer player's units pick a civilian that attacks them or an ally as a target. | Ares |
| [`AutoTarget.InsignificantWhenMindControlled`](../manual/content/keys/autotarget.insignificantwhenmindcontrolled--global-rules.md) | `yes` | Controls whether mind-controlled insignificant objects can be auto-targeted. | Phobos |
| [`BerserkROFMultiplier`](../manual/content/keys/berserkrofmultiplier.md) | `0.5` | Multiplies the reload time of a berserk object; smaller fires faster. | Ares |
| [`BerzerkMission`](../manual/content/keys/berzerkmission--global-rules.md) | `Hunt` | Sets the mission berzerk units run (enhanced berzerk). | Phobos |
| [`Crit.AnimOnAffectedTargets`](../manual/content/keys/crit.animonaffectedtargets--global-rules.md) | `no` | Whether critical hit animations play on the objects hit, for warheads that do not say. | Phobos |
| [`Crit.ApplyChancePerTarget`](../manual/content/keys/crit.applychancepertarget--global-rules.md) | `no` | Whether each object gets its own critical hit roll, for warheads that do not say. | Phobos |
| [`Crit.ExtraDamage.ApplyFirepowerMult`](../manual/content/keys/crit.extradamage.applyfirepowermult--global-rules.md) | `no` | Whether critical hit damage takes the firer's firepower bonuses, for warheads that do not say. | Phobos |
| [`Crit.SuppressWhenIntercepted`](../manual/content/keys/crit.suppresswhenintercepted--global-rules.md) | `no` | Whether shot down projectiles deal critical hits, for warheads that do not say. | Phobos |
| [`CrushSpeed`](../manual/content/keys/crushspeed.md) | `1.0` | The fraction of its full speed an accelerating vehicle is held to while it crushes sandbags. | OpenYR |
| [`DamageAlliesMultiplier`](../manual/content/keys/damagealliesmultiplier--global-rules.md) | `1.0` | The multiplier for the damage to objects of houses allied with the firer. | Phobos |
| [`DamageAlliesMultiplier.Berzerk`](../manual/content/keys/damagealliesmultiplier.berzerk--global-rules.md) | ``DamageAlliesMultiplier`` | The multiplier for the damage to objects of allied houses when the firer is berzerk. | Phobos |
| [`DamageAlliesMultiplier.NotAffectsEnemies`](../manual/content/keys/damagealliesmultiplier.notaffectsenemies.md) | ``DamageAlliesMultiplier`` | The `DamageAlliesMultiplier` of warheads with `AffectsEnemies=no`. | Phobos |
| [`DamageEnemiesMultiplier`](../manual/content/keys/damageenemiesmultiplier--global-rules.md) | `1.0` | The multiplier for the damage to objects of other houses. | Phobos |
| [`DamageEnemiesMultiplier.Berzerk`](../manual/content/keys/damageenemiesmultiplier.berzerk--global-rules.md) | ``DamageEnemiesMultiplier`` | The multiplier for the damage to objects of other houses when the firer is berzerk. | Phobos |
| [`DamageOwnerMultiplier`](../manual/content/keys/damageownermultiplier--global-rules.md) | `1.0` | The multiplier for the damage to objects of the same house as the firer. | Phobos |
| [`DamageOwnerMultiplier.Berzerk`](../manual/content/keys/damageownermultiplier.berzerk--global-rules.md) | ``DamageOwnerMultiplier`` | The multiplier for the damage to objects of the same house when the firer is berzerk. | Phobos |
| [`DamageOwnerMultiplier.NotAffectsEnemies`](../manual/content/keys/damageownermultiplier.notaffectsenemies.md) | ``DamageOwnerMultiplier`` | The `DamageOwnerMultiplier` of warheads with `AffectsEnemies=no`. | Phobos |
| [`EMPAIRecoverMission`](../manual/content/keys/empairecovermission.md) | Hunt with Ares rules; otherwise no mission, so the object keeps the one it had | The mission a computer player's object takes up again when an EMP wears off. | Ares |
| [`FallingDownDamage`](../manual/content/keys/fallingdowndamage--global-rules.md) | `1.0` | The default of `FallingDownDamage` for the types that do not set it. | Phobos |
| [`FallingDownDamage.AllowEMP`](../manual/content/keys/fallingdowndamage.allowemp--global-rules.md) | `yes` | The default of `FallingDownDamage.AllowEMP` for the types that do not set it. | Phobos |
| [`Interceptor.ApplyFirepowerMult`](../manual/content/keys/interceptor.applyfirepowermult--global-rules.md) | `yes` | Whether shots at projectiles carry the firer's firepower bonuses, for interceptors that do not say. | Phobos |
| [`Interceptor.GuardRange.IsCylindrical`](../manual/content/keys/interceptor.guardrange.iscylindrical--global-rules.md) | `no` | Whether guard ranges ignore height, for interceptors that do not say. | Phobos |
| [`IvanBombAttachToCenter`](../manual/content/keys/ivanbombattachtocenter--global-rules.md) | `no` | Attaches Ivan bomb visuals to the object center. | Phobos |
| [`MergeBuildingDamage`](../manual/content/keys/mergebuildingdamage--global-rules.md) | `no` | Whether a structure takes the damage to all its cells in reach as one hit. | Phobos |
| [`MissileSpawnAttackCell`](../manual/content/keys/missilespawnattackcell--global-rules.md) | Yes when the rules are written for Phobos, as PhobosRules says, otherwise no | A spawned missile flies to the center of the target cell. | Phobos |
| [`OpenTransport.DamageMultiplier`](../manual/content/keys/opentransport.damagemultiplier--global-rules.md) | `1.0` | `OpenTransport.DamageMultiplier` in `[CombatDamage]` multiplies the damage of a passenger's shots from an `OpenTopped=yes` transport, unless the passenger's own type sets ... | Phobos |
| [`OpenTransport.RangeBonus`](../manual/content/keys/opentransport.rangebonus--global-rules.md) | `0` | `OpenTransport.RangeBonus` in `[CombatDamage]` is the range bonus, in whole cells, that a passenger adds for itself when firing from an `OpenTopped=yes` transport, unless its own ... | Phobos |
| [`Parasite.DisableParticleSystem`](../manual/content/keys/parasite.disableparticlesystem--global-rules.md) | `no` | Whether the bites of the parasite make no sparks. | Phobos |
| [`PenetratesTransport.Level`](../manual/content/keys/penetratestransport.level--global-rules.md) | `10` | Whether a warhead reaches the passengers of a transport. | Phobos |
| [`PlayerAutoRepel`](../manual/content/keys/playerautorepel.md) | `no` | With yes, a human player's units pick a civilian that attacks them or an ally as a target. | Ares |
| [`ProjectileInterceptable`](../manual/content/keys/projectileinterceptable--global-rules.md) | `no` | Whether interceptors can shoot at projectiles that do not say. | Phobos |
| [`ProjectileRange.ApplyModifiers`](../manual/content/keys/projectilerange.applymodifiers--global-rules.md) | Yes when the rules are written for Phobos, as PhobosRules says, otherwise no | The value of `ProjectileRange.ApplyModifiers` for all that do not set it. | Phobos |
| [`Psychedelic.StackingMode`](../manual/content/keys/psychedelic.stackingmode--global-rules.md) | ``override`` | How a hit changes the time a target is still berzerk. | Phobos |
| [`ReturnWarhead.ApplyChancePerTarget`](../manual/content/keys/returnwarhead.applychancepertarget--global-rules.md) | `no` | Whether the chance of `ReturnWarhead` is rolled for each target. | Phobos |
| [`ShieldApplyArmorMult`](../manual/content/keys/shieldapplyarmormult--global-rules.md) | `no` | Whether shields are divided by their object's armor multipliers, for shield types that do not say. | Phobos |
| [`Shrapnel.AffectsBuildings`](../manual/content/keys/shrapnel.affectsbuildings--global-rules.md) | `no` | Whether shrapnel goes off on a structure, for projectiles that do not say. | Phobos |
| [`Shrapnel.AffectsGround`](../manual/content/keys/shrapnel.affectsground--global-rules.md) | `no` | Whether shrapnel goes off on a cell with no object on it, for projectiles that do not say. | Phobos |
| [`Shrapnel.ObeyWarheadTriggerConditions`](../manual/content/keys/shrapnel.obeywarheadtriggerconditions--global-rules.md) | `no` | The value of `Shrapnel.ObeyWarheadTriggerConditions` for all that do not set it. | Phobos |
| [`Splits.AllowRepeatTargets`](../manual/content/keys/splits.allowrepeattargets--global-rules.md) | `no` | Whether split bomblets can target an object more than once, for projectiles that do not say. | Phobos |
| [`Splits.TargetingDistance.Cylindrical`](../manual/content/keys/splits.targetingdistance.cylindrical--global-rules.md) | `no` | Whether split candidate searches ignore height, for projectiles that do not say. | Phobos |
| [`Splits.UseWeaponTargeting`](../manual/content/keys/splits.useweapontargeting--global-rules.md) | `no` | Whether split candidates are filtered by the AirburstWeapon's targeting, for projectiles that do not say. | Phobos |
| [`Temporal.ApplyMultiplier`](../manual/content/keys/temporal.applymultiplier--global-rules.md) | `no` | Whether the firepower of the firer and the armor bonuses of the target change the speed of the warp. | Phobos |
| [`Temporal.ApplyVersus`](../manual/content/keys/temporal.applyversus--global-rules.md) | `no` | Whether the armor of the target slows down the warp of a temporal warhead. | Phobos |
| [`TiberiumExplosiveAnim`](../manual/content/keys/tiberiumexplosiveanim.md) | `none` | The animation of the blast a destroyed harvester's ore sets off, under Ares rules. | Ares |
| [`TiberiumExplosiveWarhead`](../manual/content/keys/tiberiumexplosivewarhead.md) | none, so the blast does no damage | The warhead of the blast a destroyed harvester's ore sets off, under Ares rules. | Ares |
| [`Warhead.PreventScatter`](../manual/content/keys/warhead.preventscatter--global-rules.md) | `no` | Global default for stopping warheads from scattering infantry. | Phobos |

### [CrateRules]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`ArmorCrateStacks`](../manual/content/keys/armorcratestacks--global-rules.md) | `no` | Lets an armor crate upgrade an object that an earlier armor crate already upgraded. | OpenTS |
| [`CrateMoneyBonus`](../manual/content/keys/cratemoneybonus--global-rules.md) | `900` | The most credits a money crate adds at random to its configured amount. | OpenTS |
| [`CrateOnlyOnLand`](../manual/content/keys/crateonlyonland--global-rules.md) | `no` | Limits crate spawning to land cells. | Phobos |
| [`FirepowerCrateStacks`](../manual/content/keys/firepowercratestacks--global-rules.md) | `no` | Lets a firepower crate upgrade an object that an earlier firepower crate already upgraded. | OpenTS |
| [`FreeMCV.CreditsThreshold`](../manual/content/keys/freemcv.creditsthreshold--global-rules.md) | `1500` | Credits a house must exceed before a crate can give the free MCV. | Phobos |
| [`RandomCrateMoney`](../manual/content/keys/randomcratemoney.md) | `900` | The most credits a money crate adds at random; another name for CrateMoneyBonus. | Ares |
| [`UnitCrateVehicleCap`](../manual/content/keys/unitcratevehiclecap--global-rules.md) | `50` | Vehicle count above which unit crates give money. | Phobos |

### [General]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AIAirTargetingFix`](../manual/content/keys/aiairtargetingfix--global-rules.md) | `no` | A computer player finds soldiers and vehicles in the air when it looks over the whole map for a target. | Phobos |
| [`AIAllToHunt`](../manual/content/keys/aialltohunt--global-rules.md) | `yes` | Controls whether stalled skirmish AIs send all units to hunt. | Phobos |
| [`AIAttackModesFire`](../manual/content/keys/aiattackmodesfire.md) | `no` | Whether a computer house fires super weapons that name the Attack, LowPower or LowPowerAttack targeting mode. | OpenYR |
| [`AIChronoSphereSW`](../manual/content/keys/aichronospheresw--global-rules.md) | The last superweapon of the ChronoSphere type counts | Names the Chrono Sphere superweapon the AI uses for script actions 56, 57 and 10104. | Phobos |
| [`AIChronoWarpSW`](../manual/content/keys/aichronowarpsw--global-rules.md) | Computed; see the page | Names the Chrono Warp superweapon the AI uses for script actions 56, 57 and 10104. | Phobos |
| [`AIFireSale`](../manual/content/keys/aifiresale--global-rules.md) | `yes` | Controls whether stalled skirmish AIs sell their buildings. | Phobos |
| [`AIFireSaleDelay`](../manual/content/keys/aifiresaledelay--global-rules.md) | `0` | Frame delay before the AI fire sale starts. | Phobos |
| [`AIFriendlyDistance`](../manual/content/keys/aifriendlydistance.md) | The value of AISafeDistance | How many cells from its own base center a team gathers on a Regroup at friendly base line. | Ares |
| [`AIGuardAreaTargetingDelay`](../manual/content/keys/aiguardareatargetingdelay--global-rules.md) | The [General] key GuardAreaTargetingDelay applies | The value of `AIGuardAreaTargetingDelay` for all that do not set it. | Phobos |
| [`AINormalTargetingDelay`](../manual/content/keys/ainormaltargetingdelay--global-rules.md) | The [General] key NormalTargetingDelay applies | The value of `AINormalTargetingDelay` for all that do not set it. | Phobos |
| [`AIParadropMission`](../manual/content/keys/aiparadropmission--global-rules.md) | `none` | The default of `AIParadropMission` for the types that do not set it. | Phobos |
| [`AircraftFiringForceScatter`](../manual/content/keys/aircraftfiringforcescatter.md) | `yes` | The default of `FiringForceScatter` for all aircraft. | Phobos |
| [`AircraftRetreatToEdge`](../manual/content/keys/aircraftretreattoedge.md) | `default` | The default of `RetreatToEdge` for all aircraft. | Phobos |
| [`AircraftSpawnFromEdge`](../manual/content/keys/aircraftspawnfromedge.md) | `default` | The default of `SpawnFromEdge` for all aircraft. | Phobos |
| [`AircraftWaypointReload`](../manual/content/keys/aircraftwaypointreload--global-rules.md) | `yes` | Lets an armed aircraft with limited ammunition take planned orders in planning mode, and resume them after it rearms at a dock. | OpenYR |
| [`AirstrikeRechargeAnyTarget`](../manual/content/keys/airstrikerechargeanytarget--global-rules.md) | `yes` | Whether a recharging airstrike refuses a call on any target, or only on the last strike's target. | OpenYR |
| [`AISuperWeaponDelay`](../manual/content/keys/aisuperweapondelay.md) | it looks when it makes its other decisions | The frames between the times at which a computer player looks whether it can fire a superweapon. | Phobos |
| [`AllowBeaconHotKeyInSinglePlayer`](../manual/content/keys/allowbeaconhotkeyinsingleplayer--global-rules.md) | `no` | Allows the beacon placement hotkey in single player. | Phobos |
| [`AllowDamageOnSelf`](../manual/content/keys/allowdamageonself--global-rules.md) | `no` | Whether the area damage of the warhead also hurts the object that fired it. | Phobos |
| [`AllowDeployControlledMCV`](../manual/content/keys/allowdeploycontrolledmcv--global-rules.md) | `no` | Lets a mind-controlled MCV deploy. | Phobos |
| [`AmphibiousEnter`](../manual/content/keys/amphibiousenter--global-rules.md) | `no` | Whether passengers can board vehicle transports that stand on water, for types that do not say. | Phobos |
| [`AmphibiousUnload`](../manual/content/keys/amphibiousunload--global-rules.md) | `no` | Whether vehicle transports unload onto cells their passengers' speed type can cross, for types that do not say. | Phobos |
| [`AnimCraterDestroyTiberium`](../manual/content/keys/animcraterdestroytiberium.md) | `yes` | The `Crater.DestroyTiberium` of animations without their own. | Phobos |
| [`ApplyModifiersOnNegativeDamage`](../manual/content/keys/applymodifiersonnegativedamage--global-rules.md) | `no` | The value of `ApplyModifiersOnNegativeDamage` for all that do not set it. | Phobos |
| [`ApproachTarget.StopWhenInRange`](../manual/content/keys/approachtarget.stopwheninrange--global-rules.md) | `no` | Whether objects stop as soon as their target is in range, for types that do not say. | Phobos |
| [`ArtImageSwap`](../manual/content/keys/artimageswap--global-rules.md) | `no` | Enables the art Image key on all techno types. | Phobos |
| [`AttachEffect.ReplaceLongerDuration`](../manual/content/keys/attacheffect.replacelongerduration--global-rules.md) | `no` | Whether attaching an effect again restarts it even when it has more time left, for weapons and warheads that do not say. | Phobos |
| [`AttachEffects.AttachOnOwnerChange`](../manual/content/keys/attacheffects.attachonownerchange.md) | `no` | Whether an object a house takes over gets its new country's attached effects, for countries that do not say. | Phobos |
| [`AttackMove.StopWhenTargetAcquired`](../manual/content/keys/attackmove.stopwhentargetacquired--global-rules.md) | `no` | Whether objects stop as soon as their target is in range, for types that do not say. | Phobos |
| [`AutoRemoveEarliestBeacon`](../manual/content/keys/autoremoveearliestbeacon--global-rules.md) | `no` | Removes the oldest beacon automatically when the beacon limit is hit. | Phobos |
| [`BalloonHoverPathingFix`](../manual/content/keys/balloonhoverpathingfix--global-rules.md) | `no` | A BalloonHover unit in the air takes no notice of what stands on the ground when its way is picked. | Phobos |
| [`BountyEnablers`](../manual/content/keys/bountyenablers.md) | `none` | The structures a house must own before it collects any bounty. | Ares |
| [`BuildingGuardRetryDelay`](../manual/content/keys/buildingguardretrydelay.md) | the delay of the guard mission | The frames between two looks of an armed structure for a target. | Phobos |
| [`BuildingProductionQueue`](../manual/content/keys/buildingproductionqueue.md) | `no` | With yes, structures can be queued behind the one under construction, as units are. | Phobos |
| [`BuildingRadioLink.SyncOwner`](../manual/content/keys/buildingradiolink.syncowner--global-rules.md) | `yes` | Whether units docked with a structure change their owner together with it. | Phobos |
| [`BuildingStartFacing`](../manual/content/keys/buildingstartfacing.md) | `StartFacing` in the art section of the structure | The direction of a structure's turret when it is placed, from 0 to 255. | Phobos |
| [`BuildingStartFacing.Random`](../manual/content/keys/buildingstartfacing.random.md) | `no` | Whether the turret of a structure has a random direction when it is placed. | Phobos |
| [`BuildingTypeSelectable`](../manual/content/keys/buildingtypeselectable.md) | `no` | With yes, the type-select key selects structures of the selected types too. | Phobos |
| [`BuildingWaypoints`](../manual/content/keys/buildingwaypoints--global-rules.md) | `no` | Allows buildings to use waypoints. | Phobos |
| [`BunkerStateUpdateDelay`](../manual/content/keys/bunkerstateupdatedelay--global-rules.md) | `15` | The frames between the steps in which a tank bunker takes in a vehicle or lets it out. | Phobos |
| [`ChronoErasedSuperWeapons`](../manual/content/keys/chronoerasedsuperweapons--global-rules.md) | `no` | Whether a superweapon that a structure grants stays usable while a Chrono Legionnaire erases that structure. | OpenYR |
| [`ChronoInfantryCrush`](../manual/content/keys/chronoinfantrycrush.md) | `yes` | Sets whether a chronoshifted infantryman destroys a vehicle or aircraft on its landing cell, or dies instead. | Ares |
| [`ChronoSparkleBuildingDisplayPositions`](../manual/content/keys/chronosparklebuildingdisplaypositions--global-rules.md) | `occupantslots` | Chooses where chrono sparkles appear on buildings. | Phobos |
| [`ChronoSparkleDisplayDelay`](../manual/content/keys/chronosparkledisplaydelay--global-rules.md) | `24` | Sets frame delay between chrono sparkle animations. | Phobos |
| [`ChronoSphereDelay`](../manual/content/keys/chronospheredelay--global-rules.md) | `0` | The default of `ChronoSphereDelay` for the types that do not set it. | Phobos |
| [`ChronoSpherePreDelay`](../manual/content/keys/chronospherepredelay--global-rules.md) | `60` | The default of `ChronoSpherePreDelay` for the types that do not set it. | Phobos |
| [`Cloak.KickOutParasite`](../manual/content/keys/cloak.kickoutparasite--global-rules.md) | `yes` | The value of `Cloak.KickOutParasite` for all that do not set it. | Phobos |
| [`CloningFacilityIgnoresFactories`](../manual/content/keys/cloningfacilityignoresfactories.md) | `yes` | Whether a cloning structure that also builds objects is passed over when vehicles are copied. | OpenYR |
| [`Conventional.IgnoreUnits`](../manual/content/keys/conventional.ignoreunits--global-rules.md) | `no` | Whether a `Conventional=yes` warhead splashes when it hits a ship. | Phobos |
| [`CreateAnimsOnZeroDamage`](../manual/content/keys/createanimsonzerodamage--global-rules.md) | `no` | Whether the animation of the warhead also plays for a damage of 0. | Phobos |
| [`CrushSlowdownMultiplier`](../manual/content/keys/crushslowdownmultiplier--global-rules.md) | `1.0` | The default of `CrushSlowdownMultiplier` for the types that do not set it. | Phobos |
| [`CustomGS`](../manual/content/keys/customgs--global-rules.md) | `no` | Turns on custom single-player game speed values built from the CustomGS<n> keys. | Phobos |
| [`DamageAirConsiderBridges`](../manual/content/keys/damageairconsiderbridges.md) | `no` | With yes, a blast on a bridge deck measures its height from the deck when deciding whether it reaches objects in the air. | Ares |
| [`DamagedSpeed`](../manual/content/keys/damagedspeed--global-rules.md) | `0.75` | The default of `DamagedSpeed` for the types that do not set it. | Phobos |
| [`Debris.Conventional`](../manual/content/keys/debris.conventional--global-rules.md) | `no` | Whether the warhead throws no debris when it bursts on water. | Phobos |
| [`DecloakDamagedTargets`](../manual/content/keys/decloakdamagedtargets--global-rules.md) | `yes` | Whether hits uncloak the objects they damage, for warheads that do not say. | Phobos |
| [`Degrade.AmountConsumer`](../manual/content/keys/degrade.amountconsumer.md) | `1` | Hitpoints a structure that needs power loses at each low-power wear step. | Ares |
| [`Degrade.AmountNormal`](../manual/content/keys/degrade.amountnormal.md) | `0` | Hitpoints a structure that needs no power loses at each low-power wear step. | Ares |
| [`Degrade.Enabled`](../manual/content/keys/degrade.enabled.md) | `no` | Lets a house short of power slowly lose strength on its structures. | Ares |
| [`Degrade.Percentage`](../manual/content/keys/degrade.percentage--global-rules.md) | `[AudioVisual]` `ConditionYellow` | The share of full strength down to which structures wear in low power. | Ares |
| [`DestroyAnim.Random`](../manual/content/keys/destroyanim.random--global-rules.md) | `yes` | The default of `DestroyAnim.Random` for the types that do not set it. | Phobos |
| [`DiscardOn.ConsiderHarvestingAsStationary`](../manual/content/keys/discardon.considerharvestingasstationary--global-rules.md) | `yes` | Whether a harvesting object counts as stationary for DiscardOn, for effect types that do not say. | Phobos |
| [`DiscardOn.MoveBasedOnDestination`](../manual/content/keys/discardon.movebasedondestination--global-rules.md) | `no` | Whether an object with a destination counts as moving for DiscardOn, for effect types that do not say. | Phobos |
| [`DiscardOn.Sequences.Immediate`](../manual/content/keys/discardon.sequences.immediate--global-rules.md) | `yes` | Whether an infantry sequence discards an effect as it plays or when it ends, for effect types that do not say. | Phobos |
| [`DisguiseBlinkingVisibility`](../manual/content/keys/disguiseblinkingvisibility.md) | `owner` | The houses that see a disguised object change between its disguise and itself. | Phobos |
| [`DropPodMaximum`](../manual/content/keys/droppodmaximum.md) | `DropPodInfantryMaximum`, which starts at 5 | The Ares name of DropPodInfantryMaximum, the largest squad the Drop Pods superweapon drops. | Ares |
| [`DropPodMinimum`](../manual/content/keys/droppodminimum.md) | `DropPodInfantryMinimum`, which starts at 3 | The Ares name of DropPodInfantryMinimum, the smallest squad the Drop Pods superweapon drops. | Ares |
| [`DropPodTrailer`](../manual/content/keys/droppodtrailer--global-rules.md) | SMOKEY, and only while DropPodWeapon is set | The animation a falling drop pod leaves behind every six frames. | Ares |
| [`DropPodTypes`](../manual/content/keys/droppodtypes.md) | none, so the elite E1 and E2 | The infantry types a Drop Pods superweapon without DropPod.Types drops. | Ares |
| [`EMEffectPulse`](../manual/content/keys/emeffectpulse--global-rules.md) | no when the rules declare any armor type in an Ares `[ArmorTypes]` section, otherwise yes | Whether a warhead with `EMEffect=yes` and no `EMP.Duration=` makes the stock electromagnetic pulse where it hits. | OpenYR |
| [`EnemyInsignia`](../manual/content/keys/enemyinsignia.md) | `yes` | Whether players not allied with an object's owner see its rank insignia, unless the type decides. | Ares, Phobos |
| [`EnemyWrench`](../manual/content/keys/enemywrench.md) | `yes` | With no, only a structure's owner, its allies and observers see the repair wrench over it. | Ares |
| [`EngineerAlwaysCaptureTech`](../manual/content/keys/engineeralwayscapturetech.md) | `yes` | With yes, an engineer captures a tech structure whatever its strength. | Ares |
| [`Explodes.DuringBuildup`](../manual/content/keys/explodes.duringbuildup--global-rules.md) | `yes` | The default of `Explodes.DuringBuildup` for the types that do not set it. | Phobos |
| [`Explodes.KillPassengers`](../manual/content/keys/explodes.killpassengers--global-rules.md) | `yes` | Whether exploding objects kill their passengers, for types that do not say. | Phobos |
| [`ExtendedAircraftMissions`](../manual/content/keys/extendedaircraftmissions--global-rules.md) | `no` | Whether aircraft types use the extended flight behaviour, for types that do not say. | Phobos |
| [`ExtendedAircraftMissions.UnlandDamage`](../manual/content/keys/extendedaircraftmissions.unlanddamage--global-rules.md) | `-1` | The damage an aircraft takes every four frames with no dock to land at, for types that do not say. | Phobos |
| [`FallingDownTargetingFix`](../manual/content/keys/fallingdowntargetingfix--global-rules.md) | `no` | Weapons that reach only the air pick falling objects such as paratroopers as targets. | Phobos |
| [`FirestormTriggerHumans`](../manual/content/keys/firestormtriggerhumans.md) | `no` | Whether the Activate and Deactivate Firestorm Defense trigger actions work on a house a player controls. | Ares |
| [`FixRepairStepCost`](../manual/content/keys/fixrepairstepcost--global-rules.md) | `no` | Uses a more precise repair cost calculation. | Phobos |
| [`ForceAAWeapon.InRange.ApplyRangeModifiers`](../manual/content/keys/forceaaweapon.inrange.applyrangemodifiers--global-rules.md) | `no` | Whether ForceAAWeapon.InRange distances include range changes, for object types that do not say. | Phobos |
| [`ForceWeapon.InRange.ApplyRangeModifiers`](../manual/content/keys/forceweapon.inrange.applyrangemodifiers--global-rules.md) | `no` | Whether ForceWeapon.InRange distances include range changes, for object types that do not say. | Phobos |
| [`ForceWeapon.InRange.TechnoOnly`](../manual/content/keys/forceweapon.inrange.technoonly--global-rules.md) | `yes` | Whether the distance lists apply only against objects, for object types that do not say. | Phobos |
| [`GatherWhenMCVDeploy`](../manual/content/keys/gatherwhenmcvdeploy--global-rules.md) | `yes` | Controls whether the AI gathers forces at its deployed MCV. | Phobos |
| [`HarvesterDumpAmount`](../manual/content/keys/harvesterdumpamount--global-rules.md) | `0` | The default of `HarvesterDumpAmount` for the types that do not set it. | Phobos |
| [`HarvesterScanAfterUnload`](../manual/content/keys/harvesterscanafterunload--global-rules.md) | `no` | Whether harvesters look for nearer ore after unloading, for types that do not say. | Phobos |
| [`HoverDrownable`](../manual/content/keys/hoverdrownable--global-rules.md) | `yes` | The default of `HoverDrownable` for the types that do not set it. | Phobos |
| [`InfantryAutoDeploy`](../manual/content/keys/infantryautodeploy--global-rules.md) | `no` | The default of `InfantryAutoDeploy` for the types that do not set it. | Phobos |
| [`InfantryGainSelfHealCap`](../manual/content/keys/infantrygainselfhealcap--global-rules.md) | There is no limit | Caps the healing that InfantryGainSelfHeal buildings give. | Phobos |
| [`JumpjetClimbIgnoreBuilding`](../manual/content/keys/jumpjetclimbignorebuilding--global-rules.md) | `no` | The default of `JumpjetClimbIgnoreBuilding` for the types that do not set it. | Phobos |
| [`JumpjetClimbPredictHeight`](../manual/content/keys/jumpjetclimbpredictheight.md) | `no` | A jumpjet climbs for the highest cell up to five cells ahead. | Phobos |
| [`JumpjetClimbWithoutCutOut`](../manual/content/keys/jumpjetclimbwithoutcutout.md) | `no` | A jumpjet does not stop to climb. | Phobos |
| [`KeepAlive.Aircraft`](../manual/content/keys/keepalive.aircraft--global-rules.md) | `no` | Default KeepAlive value for aircraft. | Phobos |
| [`KeepAlive.Buildings`](../manual/content/keys/keepalive.buildings--global-rules.md) | `yes` | Default KeepAlive value for buildings that do not set their own. | Phobos |
| [`KeepAlive.Defenses`](../manual/content/keys/keepalive.defenses--global-rules.md) | `yes` | Default KeepAlive value for defense buildings. | Phobos |
| [`KeepAlive.Infantry`](../manual/content/keys/keepalive.infantry--global-rules.md) | `no` | Default KeepAlive value for infantry. | Phobos |
| [`KeepAlive.Units`](../manual/content/keys/keepalive.units--global-rules.md) | `no` | Default KeepAlive value for vehicles. | Phobos |
| [`KeepWarheadVerses`](../manual/content/keys/keepwarheadverses--global-rules.md) | yes when the rules declare any armor type in an Ares `[ArmorTypes]` section, otherwise no | Whether a warhead section that is read again without its own `Verses=` keeps the values it already has. | OpenYR |
| [`LargeSidebarStrips`](../manual/content/keys/largesidebarstrips--global-rules.md) | `no` | Lets each sidebar strip hold 225 cameos instead of 75. | OpenYR |
| [`LightningRodRange`](../manual/content/keys/lightningrodrange.md) | `4` | How many cells away a lightning storm cloud is drawn to a structure with LightningRod=yes. | OpenYR |
| [`MenuBattleViewHeight`](../manual/content/keys/menubattleviewheight.md) | `1080` | The height, in map pixels, that the main menu's background battle shows. | OpenYR |
| [`Message.SilosNeeded`](../manual/content/keys/message.silosneeded.md) | `none` | The CSF label printed with the silos needed warning. | Ares |
| [`MindControl.IgnoreSize`](../manual/content/keys/mindcontrol.ignoresize--global-rules.md) | `yes` | Whether mind controllers count every unit as one slot, for types that do not say. | Phobos |
| [`MindControl.ThreatDelay`](../manual/content/keys/mindcontrol.threatdelay--global-rules.md) | `0` | The frames in which units do not pick an object that was just mind controlled as their target. | Phobos |
| [`MindControlLink.VisibleToHouse`](../manual/content/keys/mindcontrollink.visibletohouse--global-rules.md) | `all` | Which players see mind control links, for controller types that do not say. | Phobos |
| [`MissileLaunchHoldsMove`](../manual/content/keys/missilelaunchholdsmove.md) | `yes` | Holds a spawner's move while the missile it launched is still on its pad or taking off. | OpenYR |
| [`MoveToCellWide`](../manual/content/keys/movetocellwide--global-rules.md) | yes when the rules declare any armor type in an Ares `[ArmorTypes]` section, otherwise no | Whether a Move to Cell team script line on a map with `NewINIFormat=4` or higher gives its cell as `1000 * Y + X`. | OpenYR |
| [`MultiMindControl.ReleaseVictim`](../manual/content/keys/multimindcontrol.releasevictim--global-rules.md) | `no` | Whether full controllers with several slots let go of units for a new one, for types that do not say. | Phobos |
| [`MultipleFactoryCap`](../manual/content/keys/multiplefactorycap--global-rules.md) | `0` | The most factories of one category that count toward the MultipleFactory build-time adjustment. | OpenTS |
| [`MutateFriendly`](../manual/content/keys/mutatefriendly.md) | `yes` | Whether the genetic mutator also mutates infantry of the firing house and its allies. | OpenYR |
| [`NoQueueUpToEnter`](../manual/content/keys/noqueueuptoenter--global-rules.md) | `no` | Whether passengers board vehicle transports as soon as they are close, for types that do not say. | Phobos |
| [`NoQueueUpToEnter.BoardDistance`](../manual/content/keys/noqueueuptoenter.boarddistance--global-rules.md) | `384` | The board distance, in leptons, of transports that do not set one. | Phobos |
| [`NoQueueUpToEnter.Buildings`](../manual/content/keys/noqueueuptoenter.buildings--global-rules.md) | `no` | Global default for whether passengers board buildings without queuing. | Phobos |
| [`NoQueueUpToUnload`](../manual/content/keys/noqueueuptounload--global-rules.md) | `no` | Whether vehicle transports unload all their passengers in one frame, for types that do not say. | Phobos |
| [`NoQueueUpToUnload.Buildings`](../manual/content/keys/noqueueuptounload.buildings--global-rules.md) | `no` | Global default for whether passengers leave buildings without queuing. | Phobos |
| [`NotHuman.RandomDeathSequence`](../manual/content/keys/nothuman.randomdeathsequence--global-rules.md) | `no` | The default of `NotHuman.RandomDeathSequence` for the types that do not set it. | Phobos |
| [`NoTurret.TrackTarget`](../manual/content/keys/noturret.tracktarget--global-rules.md) | `no` | The default of `NoTurret.TrackTarget` for the types that do not set it. | Phobos |
| [`OnlyUseLandSequences`](../manual/content/keys/onlyuselandsequences--global-rules.md) | `no` | The default of `OnlyUseLandSequences` for the types that do not set it. | Phobos |
| [`OpenTopped.CheckTransportDisableWeapons`](../manual/content/keys/opentopped.checktransportdisableweapons--global-rules.md) | `no` | Whether passengers firing out of open-topped transports hold fire while the transport’s weapons are disabled, for transport types that do not say. | Phobos |
| [`OpenTopped.DecloakToFire`](../manual/content/keys/opentopped.decloaktofire--global-rules.md) | `no` | The value of `OpenTopped.DecloakToFire` for all that do not set it. | Phobos |
| [`OpenTopped.FireWhileMoving`](../manual/content/keys/opentopped.firewhilemoving--global-rules.md) | `yes` | The value of `OpenTopped.FireWhileMoving` for all that do not set it. | Phobos |
| [`OpenTopped.IgnoreRangefinding`](../manual/content/keys/opentopped.ignorerangefinding--global-rules.md) | `no` | Whether open-topped transports keep their own weapon range, for types that do not say. | Phobos |
| [`OpenTopped.UseTransportRangeModifiers`](../manual/content/keys/opentopped.usetransportrangemodifiers--global-rules.md) | `no` | Whether passengers firing out of open-topped transports take the transport’s weapon range modifiers, for transport types that do not say. | Phobos |
| [`OpenTransport.FireWhileMoving`](../manual/content/keys/opentransport.firewhilemoving--global-rules.md) | `yes` | The value of `OpenTransport.FireWhileMoving` for all that do not set it. | Phobos |
| [`OverlayExplodeThreshold`](../manual/content/keys/overlayexplodethreshold.md) | `0` | The blast damage an Explodes=yes overlay withstands before it goes off. | Ares |
| [`ParadropDelay`](../manual/content/keys/paradropdelay--global-rules.md) | `5` | The default of `ParadropDelay` for the types that do not set it. | Phobos |
| [`ParadropEndDelay`](../manual/content/keys/paradropenddelay--global-rules.md) | `5` | The default of `ParadropEndDelay` for the types that do not set it. | Phobos |
| [`ParadropInUsableArea`](../manual/content/keys/paradropinusablearea.md) | `yes` | Whether a paratrooper lands only on a cell inside the usable map area. | OpenYR |
| [`ParadropMission`](../manual/content/keys/paradropmission--global-rules.md) | `none` | The default of `ParadropMission` for the types that do not set it. | Phobos |
| [`Parasite.AllowWaterExit`](../manual/content/keys/parasite.allowwaterexit--global-rules.md) | naval parasites only | The default of `Parasite.AllowWaterExit` for the types that do not set it. | Phobos |
| [`PathUnrestrictedFallback`](../manual/content/keys/pathunrestrictedfallback--global-rules.md) | `no` | Lets a route search that failed inside its corridor five times run once more with no corridor, so a unit whose corridor crosses a blocked link still finds its way. | OpenYR |
| [`PhobosRules`](../manual/content/keys/phobosrules--global-rules.md) | Computed; see the page | Whether the mod is written for Phobos, so that what Phobos changes without a key applies. | OpenYR |
| [`PlayerGuardAreaTargetingDelay`](../manual/content/keys/playerguardareatargetingdelay--global-rules.md) | The [General] key GuardAreaTargetingDelay applies | The value of `PlayerGuardAreaTargetingDelay` for all that do not set it. | Phobos |
| [`PlayerNormalTargetingDelay`](../manual/content/keys/playernormaltargetingdelay--global-rules.md) | The [General] key NormalTargetingDelay applies | The value of `PlayerNormalTargetingDelay` for all that do not set it. | Phobos |
| [`PrismSupportScale`](../manual/content/keys/prismsupportscale.md) | `100%` | The share of each supporter's modifier that a prism network under Ares rules adds to the shot. | OpenYR |
| [`Promote.IncludeSpawns`](../manual/content/keys/promote.includespawns--global-rules.md) | `no` | Whether spawned aircraft are raised to their spawner's rank, for types that do not say. | Phobos |
| [`ProneSpeed.Crawls`](../manual/content/keys/pronespeed.crawls.md) | as the game decides | The default of `ProneSpeed` for soldiers with `Crawls=yes`. | Phobos |
| [`ProneSpeed.NoCrawls`](../manual/content/keys/pronespeed.nocrawls.md) | as the game decides | The default of `ProneSpeed` for soldiers with `Crawls=no`. | Phobos |
| [`RadarJamDelay`](../manual/content/keys/radarjamdelay--global-rules.md) | `15` | The value of `RadarJamDelay` for all that do not set it. | Phobos |
| [`ReadLateTypes`](../manual/content/keys/readlatetypes--global-rules.md) | `yes` | Whether the section of a type that a rules key names after its type list was read is read as well. | OpenYR |
| [`ReadyToNextMission.MovingCheck`](../manual/content/keys/readytonextmission.movingcheck--global-rules.md) | No when the rules are written for Phobos, as PhobosRules says, otherwise yes | With no, an order does not wait for the end of the current move. | Phobos |
| [`RecheckPrerequisites`](../manual/content/keys/recheckprerequisites--global-rules.md) | `yes` | Removes a type's sidebar cameo and cancels its production once the house no longer meets the type's prerequisites, tech level or ownership rules. | OpenTS |
| [`ReloadInTransport`](../manual/content/keys/reloadintransport--global-rules.md) | `no` | The value of `ReloadInTransport` for all that do not set it. | Phobos |
| [`RepairStopOnInsufficientFunds`](../manual/content/keys/repairstoponinsufficientfunds.md) | `yes` | With no, a human player's structure that runs out of money for repair keeps repair on and carries on once the player can pay. | Ares |
| [`ROF.RandomDelay`](../manual/content/keys/rof.randomdelay--global-rules.md) | `0,2` | The value of `ROF.RandomDelay` for all that do not set it. | Phobos |
| [`SaveVariablesOnScenarioEnd`](../manual/content/keys/savevariablesonscenarioend--global-rules.md) | `no` | Writes the local and global variables to locals.ini and globals.ini when the scenario ends. | Phobos |
| [`ScriptedCameraHeight`](../manual/content/keys/scriptedcameraheight.md) | `900` | The height, in map pixels, that a scripted scene's zoom shows. | OpenYR |
| [`SecondaryFireSequenceLandOnly`](../manual/content/keys/secondaryfiresequencelandonly--global-rules.md) | `no`, and `yes` with `PhobosRules=yes` | The default of `SecondaryFireSequenceLandOnly` for the types that do not set it. | Phobos |
| [`SelfHealCap`](../manual/content/keys/selfhealcap.md) | `-1` | The share of maximum strength at which self-healing stops. | OpenTS |
| [`SelfHealRate`](../manual/content/keys/selfhealrate.md) | `-1` | The interval between self-healing ticks. | OpenTS |
| [`SelfHealStep`](../manual/content/keys/selfhealstep.md) | `1` | The strength one self-healing tick restores. | OpenTS |
| [`SetRecruitableOnLiberate`](../manual/content/keys/setrecruitableonliberate--global-rules.md) | `-1` | The value of `SetRecruitableOnLiberate` for all that do not set it. | Phobos |
| [`ShakeIsLocal`](../manual/content/keys/shakeislocal--global-rules.md) | `no` | Whether the warhead shakes the screen only when its burst is on the screen. | Phobos |
| [`Sinkable`](../manual/content/keys/sinkable--global-rules.md) | as the game decides | The default of `Sinkable` for the types that do not set it. | Phobos |
| [`Sinkable.SquidGrab`](../manual/content/keys/sinkable.squidgrab--global-rules.md) | `yes` | The default of `Sinkable.SquidGrab` for the types that do not set it. | Phobos |
| [`SinkSpeed`](../manual/content/keys/sinkspeed--global-rules.md) | `5` | The default of `SinkSpeed` for the types that do not set it. | Phobos |
| [`SkipCrushSlowdown`](../manual/content/keys/skipcrushslowdown--global-rules.md) | `no` | The default of `SkipCrushSlowdown` for the types that do not set it. | Phobos |
| [`SkirmishUnlimitedColors`](../manual/content/keys/skirmishunlimitedcolors--global-rules.md) | `no` | Lets skirmish and multiplayer use any number of player colors, treating spawner color indices as entries of [Colors]. | Phobos |
| [`SortCameoByName`](../manual/content/keys/sortcameobyname.md) | `no` | With yes, cameos that tie on every other sidebar rule are ordered by their type IDs before the names shown. | Phobos |
| [`Storage.TiberiumIndex`](../manual/content/keys/storage.tiberiumindex--global-rules.md) | `-1` | Picks which Tiberium type structures with refinery storage store. | Phobos |
| [`SubterraneanHeight`](../manual/content/keys/subterraneanheight--global-rules.md) | `-256` | The default of `SubterraneanHeight` for the types that do not set it. | Phobos |
| [`SubterraneanSpeed`](../manual/content/keys/subterraneanspeed--global-rules.md) | its own speed | The default of `SubterraneanSpeed` for the types that do not set it. | Phobos |
| [`TeamDelays.DynamicType`](../manual/content/keys/teamdelays.dynamictype--global-rules.md) | `startingpoint` | Chooses how skirmish TeamDelays scale with player count: startingpoint, playercount, allies, enemies, alivecount, aliveallies, aliveenemies or none. | Phobos |
| [`Temporal.KillPoweredAnim`](../manual/content/keys/temporal.killpoweredanim--global-rules.md) | `yes` | Controls whether temporal warhead damage turns off a building's powered animations. | Phobos |
| [`TiberiumDamageEnabled`](../manual/content/keys/tiberiumdamageenabled.md) | `no` | Hurts objects that are not tiberium-proof when they enter a tiberium cell. | Ares |
| [`TiberiumHealEnabled`](../manual/content/keys/tiberiumhealenabled.md) | `no` | Lets objects that heal on tiberium mend while they stand on it. | Ares |
| [`TiberiumSpreadFix`](../manual/content/keys/tiberiumspreadfix.md) | `no` | Whether a queued ore cell that can no longer spread leaves the spread queue. | Phobos |
| [`TogglePowerAllowed`](../manual/content/keys/togglepowerallowed.md) | `no` | With yes, the player gets power mode: the Power Mode command and the modern sidebar's power button. | Ares |
| [`TypeSelectUseDeploy`](../manual/content/keys/typeselectusedeploy.md) | `yes` | Under Ares rules, whether type select also picks the deployed or undeployed form of a selected type. | Ares |
| [`TypeSelectUseIFVMode`](../manual/content/keys/typeselectuseifvmode.md) | `no` | Whether selecting all units of a type takes only the `Gunner=yes` vehicles with the same weapon. | Phobos |
| [`UndeployScattersInfantry`](../manual/content/keys/undeployscattersinfantry--global-rules.md) | `no` | Whether allied soldiers standing on the cell a structure undeploys onto are moved aside and waited for. | OpenYR |
| [`UnitPowerDrain`](../manual/content/keys/unitpowerdrain.md) | `no` | Whether units with `Power` count for the power of their owner. | Phobos |
| [`UnitsGainSelfHealCap`](../manual/content/keys/unitsgainselfhealcap--global-rules.md) | There is no limit | Caps the healing that UnitsGainSelfHeal buildings give. | Phobos |
| [`UnitsUnsellable`](../manual/content/keys/unitsunsellable.md) | `no` | With yes, vehicles and aircraft cannot be sold at UnitSell docks unless their type sets Unsellable=no. | Ares |
| [`URepairStep`](../manual/content/keys/urepairstep.md) | `RepairStep` | Hitpoints a vehicle mends a step on Ares tiberium healing. | Ares |
| [`UseCameoSortOrder`](../manual/content/keys/usecameosortorder--global-rules.md) | `no` | Orders the sidebar strips by CameoSortOrder and declaration order instead of Yuri's Revenge's order. | OpenYR |
| [`Vertical.AircraftFix`](../manual/content/keys/vertical.aircraftfix--global-rules.md) | Yes when the rules are written for Phobos, as PhobosRules says, otherwise no | The value of `Vertical.AircraftFix` for all that do not set it. | Phobos |
| [`VeteranCritChance`](../manual/content/keys/veterancritchance--global-rules.md) | `1` | The critical hit chance multiplier of objects with the CRITCHANCE ability, for types that do not set one. | Phobos |
| [`VeteranEmptyReload`](../manual/content/keys/veteranemptyreload--global-rules.md) | The [General] key VeteranReload applies | The value of `VeteranEmptyReload` for all that do not set it. | Phobos |
| [`WaypointAttackFromFirst`](../manual/content/keys/waypointattackfromfirst--global-rules.md) | `yes` | Lets an attack click on a waypoint start the path at its first waypoint, so the earlier waypoints run before the attack. | OpenYR |

### [GlobalControls]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`DebugKeysEnabled`](../manual/content/keys/debugkeysenabled.md) | `yes` | With no, the Dump Types, Dump AI Base Plan and Map Snapshot keyboard commands show a message instead of running. | Ares |
| [`ForbidParallelAIQueues.Aircraft`](../manual/content/keys/forbidparallelaiqueues.aircraft.md) | `no` | Whether a computer player works one factory for aircraft at a time. | Phobos |
| [`ForbidParallelAIQueues.Building`](../manual/content/keys/forbidparallelaiqueues.building.md) | `no` | Whether a computer player works one factory for structures at a time. | Phobos |
| [`ForbidParallelAIQueues.Infantry`](../manual/content/keys/forbidparallelaiqueues.infantry.md) | `no` | Whether a computer player works one factory for infantry at a time. | Phobos |
| [`ForbidParallelAIQueues.Navy`](../manual/content/keys/forbidparallelaiqueues.navy.md) | `no` | Whether a computer player works one factory for ships at a time. | Phobos |
| [`ForbidParallelAIQueues.Vehicle`](../manual/content/keys/forbidparallelaiqueues.vehicle.md) | `no` | Whether a computer player works one factory for vehicles at a time. | Phobos |
| [`SuperWeaponSidebarKeysEnabled`](../manual/content/keys/superweaponsidebarkeysenabled.md) | `no` | With yes, the commands that fire the first ten weapons of the superweapon sidebar are listed and work. | Phobos |
| [`ToggleSuperWeaponSidebarKeyEnabled`](../manual/content/keys/togglesuperweaponsidebarkeyenabled.md) | `no` | With yes, the command that hides or shows the cameos of the superweapon sidebar is listed and works. | Phobos |

### [JumpjetControls]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`RotateOnCrash`](../manual/content/keys/rotateoncrash.md) | `yes` | The default of `JumpjetRotateOnCrash`, in `[JumpjetControls]`. | Phobos |

### [MultiplayerDialogSettings]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`ComputerAI`](../manual/content/keys/computerai.md) | `Classic` | Sets the AI of the first computer player added in a lobby. | OpenYR |

### [Radiation]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`RadApplicationDelay.Building`](../manual/content/keys/radapplicationdelay.building--global-rules.md) | 0, structures take no damage | The frames between two doses of radiation for a structure. | Phobos |
| [`RadBuildingDamageMaxCount`](../manual/content/keys/radbuildingdamagemaxcount--global-rules.md) | -1, no limit | The most cells of a structure that one patch of radiation hurts it through at a time. | Phobos |
| [`RadHasInvoker`](../manual/content/keys/radhasinvoker--global-rules.md) | `no` | Whether the damage of the radiation counts for the object that left it, while that object is alive. | Phobos |
| [`RadHasOwner`](../manual/content/keys/radhasowner--global-rules.md) | `no` | Whether the damage of the radiation counts for the house whose weapon left it. | Phobos |
| [`RadSiteWarhead.Detonate`](../manual/content/keys/radsitewarhead.detonate--global-rules.md) | `no` | Whether the warhead goes off at each object in the radiation in place of plain damage. | Phobos |
| [`RadSiteWarhead.Detonate.Full`](../manual/content/keys/radsitewarhead.detonate.full--global-rules.md) | `yes` | Whether the warhead set off at an object does all it can, or only its area damage. | Phobos |
| [`UseGlobalRadApplicationDelay`](../manual/content/keys/useglobalradapplicationdelay.md) | `yes` | Whether every kind of radiation hurts objects at the pace set in `[Radiation]`. | Phobos |

### [Sidebar]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`HarvesterCounter.Force`](../manual/content/keys/harvestercounter.force--global-rules.md) | `no` | `HarvesterCounter.Force=yes` shows the harvester counter whatever the player's `ShowSidebarCounters` says, and whatever `HarvesterCounter.Show` says. | OpenYR |
| [`PowerDelta.Force`](../manual/content/keys/powerdelta.force--global-rules.md) | `no` | `PowerDelta.Force=yes` shows the power surplus counter whatever the player's `ShowSidebarCounters` says, and whatever `PowerDelta.Show` says. | OpenYR |
| [`SupportPowersTab`](../manual/content/keys/supportpowerstab--global-rules.md) | auto, so UIMD.INI or the player decides | `SupportPowersTab=yes` puts superweapons and support powers on a tab of their own in the modern sidebar for every player, `no` keeps them on the defense tab, and any other value ... | OpenYR |

## Art

### AnimType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AltPalette.ApplyLighting`](../manual/content/keys/altpalette.applylighting.md) | the first color scheme, lit by the map | Whether the map lights an animation with `AltPalette=yes`, which takes the color of its owner with this key. | Phobos |
| [`AttachedAnimPosition`](../manual/content/keys/attachedanimposition.md) | ``default`` | Where the animation sits on its object. | Phobos |
| [`AttachedSystem`](../manual/content/keys/attachedsystem--animtype.md) | `none` | A particle system that goes along with the animation and ends with it. | Phobos |
| [`AttachFireAnimsToParent`](../manual/content/keys/attachfireanimstoparent.md) | yes with `Scorch=yes`, otherwise no | Whether the fires stay on the object the animation is on. | Phobos |
| [`ConstrainFireAnimsToCellSpots`](../manual/content/keys/constrainfireanimstocellspots.md) | `yes` | Whether the fires of the animation stand on the places a soldier can take in a cell. | Phobos |
| [`Crater.DestroyTiberium`](../manual/content/keys/crater.destroytiberium.md) | `AnimCraterDestroyTiberium` in `[General]` | Whether the crater of an animation with `Crater=yes` destroys ore. | Phobos |
| [`CreateUnit`](../manual/content/keys/createunit.md) | `no` | Turns the animation into this vehicle, soldier or aircraft when it ends. | Phobos |
| [`CreateUnit.AIMission`](../manual/content/keys/createunit.aimission.md) | the CreateUnit.Mission value | The mission a computer house's created unit starts with. | Phobos |
| [`CreateUnit.AlwaysSpawnOnGround`](../manual/content/keys/createunit.alwaysspawnonground.md) | `no` | The unit is created on the ground even when the animation is in the air. | Phobos |
| [`CreateUnit.ConsiderPathfinding`](../manual/content/keys/createunit.considerpathfinding.md) | `no` | The unit is placed on a clear cell near the animation when its own cell is blocked. | Phobos |
| [`CreateUnit.Facing`](../manual/content/keys/createunit.facing.md) | `0` | The facing of the created unit, 0 to 255. | Phobos |
| [`CreateUnit.InheritFacings`](../manual/content/keys/createunit.inheritfacings.md) | `no` | The created unit faces as the destroyed vehicle did. | Phobos |
| [`CreateUnit.InheritTurretFacings`](../manual/content/keys/createunit.inheritturretfacings.md) | `no` | The created vehicle's turret faces as the destroyed vehicle's turret did. | Phobos |
| [`CreateUnit.Mission`](../manual/content/keys/createunit.mission.md) | `Guard` | The mission the created unit starts with. | Phobos |
| [`CreateUnit.Owner`](../manual/content/keys/createunit.owner.md) | `Victim` | Picks the house that owns the created unit. | Phobos |
| [`CreateUnit.RandomFacing`](../manual/content/keys/createunit.randomfacing.md) | `yes` | With yes, the created unit gets a random facing. | Phobos |
| [`CreateUnit.RemapAnim`](../manual/content/keys/createunit.remapanim.md) | `no` | Read but not used yet. | Phobos |
| [`CreateUnit.RequireOwner`](../manual/content/keys/createunit.requireowner.md) | `no` | With yes, no unit is created when the animation has no usable owner. | Phobos |
| [`CreateUnit.SpawnAnim`](../manual/content/keys/createunit.spawnanim.md) | `none` | Animations played where the unit appears. | Phobos |
| [`CreateUnit.SpawnHeight`](../manual/content/keys/createunit.spawnheight.md) | `-1` | The height above the ground the unit is created at. | Phobos |
| [`CreateUnit.SpawnParachutedInAir`](../manual/content/keys/createunit.spawnparachutedinair.md) | `no` | An airborne animation creates its unit under a parachute. | Phobos |
| [`CustomPalette`](../manual/content/keys/custompalette.md) | none; the animation is drawn through the shared animation palette | Names a palette file that an animation, or a projectile showing the same picture, is drawn through. | Ares |
| [`Damage.ApplyFirepowerMult`](../manual/content/keys/damage.applyfirepowermult.md) | `AnimDamage.ApplyFirepowerMult` in `[CombatDamage]` | Whether the firepower bonuses of the object that made the animation multiply its damage. | Phobos |
| [`Damage.ApplyOncePerLoop`](../manual/content/keys/damage.applyonceperloop.md) | `no` | Whether the animation deals its `Damage` once in each loop. | Phobos |
| [`Damage.DealtByInvoker`](../manual/content/keys/damage.dealtbyinvoker.md) | `AnimDamage.DealtByInvoker` in `[CombatDamage]` | Whether the damage of the animation comes from the object that made it. | Phobos |
| [`Damage.Delay`](../manual/content/keys/damage.delay.md) | 0, so the damage applies on every animation frame | The animation frames between two applications of an animation's Damage. | Ares, Phobos |
| [`DetachedReport`](../manual/content/keys/detachedreport.md) | `none` | A sound that plays where the animation starts and stays there. | Phobos |
| [`DetachOnCloak`](../manual/content/keys/detachoncloak.md) | `yes` | Whether an animation on an object is removed when the object cloaks. | Phobos |
| [`Emissive`](../manual/content/keys/emissive--animtype.md) | Computed; see the page | `Emissive` sets how strongly the animation's picture can rise above paper white on HDR output. | OpenYR |
| [`ExplodeOnWater`](../manual/content/keys/explodeonwater.md) | `no` | Whether flying debris explodes on water as it does on land. | Phobos |
| [`ExtraShadow`](../manual/content/keys/extrashadow.md) | `yes` | Whether flying debris has a shadow on the ground. | Phobos |
| [`FireAnimDisallowedLandTypes`](../manual/content/keys/fireanimdisallowedlandtypes.md) | water,rock,beach,ice with `Scorch=yes`, otherwise none | The kinds of land on which the animation lights no fire. | Phobos |
| [`HideIfNoOre.Threshold`](../manual/content/keys/hideifnoore.threshold.md) | `0` | The value of the ore in the cell up to which `HideIfNoOre` hides the animation. | Phobos |
| [`LargeFireAnims`](../manual/content/keys/largefireanims.md) | the `LargeFire` in `[AudioVisual]` | The animations of the large fires. | Phobos |
| [`LargeFireChances`](../manual/content/keys/largefirechances.md) | `0.5` | The chance of each large fire. | Phobos |
| [`LargeFireCount`](../manual/content/keys/largefirecount.md) | `1` | The number of large fires. | Phobos |
| [`LargeFireDistances`](../manual/content/keys/largefiredistances.md) | `0.4375` | The distance in cells of each large fire from the animation. | Phobos |
| [`Layer.UseObjectLayer`](../manual/content/keys/layer.useobjectlayer.md) | the ground layer | The layer of an animation on an object. | Phobos |
| [`MakeInfantryOwner`](../manual/content/keys/makeinfantryowner--animtype.md) | `invoker` | The house that owns the soldier a MakeInfantry animation makes. | Ares |
| [`RestrictVisibilityIfCloaked`](../manual/content/keys/restrictvisibilityifcloaked.md) | `no` | Whether enemies do not see the animation while its object is cloaked. | Phobos |
| [`SmallFireAnims`](../manual/content/keys/smallfireanims.md) | the `SmallFire` in `[AudioVisual]` | The animations of the small fires. | Phobos |
| [`SmallFireChances`](../manual/content/keys/smallfirechances.md) | 0.5,1.0 with `Flamer=yes`, otherwise 1.0 | The chance of each small fire. | Phobos |
| [`SmallFireCount`](../manual/content/keys/smallfirecount.md) | 2 with `Flamer=yes`, otherwise 1 | The number of small fires. | Phobos |
| [`SmallFireDistances`](../manual/content/keys/smallfiredistances.md) | 0.25,0.625 with `Flamer=yes`, otherwise 0 | The distance in cells of each small fire from the animation. | Phobos |
| [`SpawnsParticle.RangeMaximum`](../manual/content/keys/spawnsparticle.rangemaximum.md) | `0.0` | The greatest distance in cells from the animation's centre at which its spawned particles appear. | Ares |
| [`SpawnsParticle.RangeMinimum`](../manual/content/keys/spawnsparticle.rangeminimum.md) | `0.0` | The least distance in cells from the animation's centre at which its spawned particles appear. | Ares |
| [`SplashAnims`](../manual/content/keys/splashanims.md) | the `SplashList` in `[CombatDamage]` | The splashes of flying debris that falls into water. | Phobos |
| [`SplashAnims.PickRandom`](../manual/content/keys/splashanims.pickrandom.md) | `no` | Whether the splash is picked from `SplashAnims` at random. | Phobos |
| [`TheaterPalette`](../manual/content/keys/theaterpalette.md) | yes for the animations of terrain tiles, otherwise no | Whether the animation uses the palette of the terrain. | Phobos |
| [`Tiled.AlignToCenter`](../manual/content/keys/tiled.aligntocenter.md) | `no` | Whether the middle of the first picture of a `Tiled=yes` animation is at its place. | Phobos |
| [`Tiled.Interval`](../manual/content/keys/tiled.interval.md) | the height of the first frame | The pixels between two pictures of an animation with `Tiled=yes`. | Phobos |
| [`Translucency.Cloaked`](../manual/content/keys/translucency.cloaked.md) | ``Translucency`` | The translucency of the animation while its object is cloaked: 0, 25, 50 or 75 percent. | Phobos |
| [`VisibleTo`](../manual/content/keys/visibleto.md) | ``all`` | The players who see the animation, as seen from its owner. | Phobos |
| [`VisibleTo.ConsiderInvokerAsOwner`](../manual/content/keys/visibleto.considerinvokerasowner.md) | `no` | Whether `VisibleTo` counts from the object that made the animation instead of its owner. | Phobos |
| [`WakeAnim`](../manual/content/keys/wakeanim.md) | the `Wake` in `[General]`, and none for a meteor | The animation played where flying debris falls into water. | Phobos |
| [`Warhead.Detonate`](../manual/content/keys/warhead.detonate.md) | `no` | Whether the warhead of flying debris bursts with all its effects. | Phobos |
| [`Weapon`](../manual/content/keys/weapon--animtype.md) | none, so the animation deals its Damage as stock | The weapon whose projectile detonates where the animation is each time its Damage applies. | Phobos |
| [`XDrawOffset`](../manual/content/keys/xdrawoffset.md) | `0` | The pixels the animation is drawn to the right of its place. | Phobos |
| [`XDrawOffset.ApplyBracketHeight`](../manual/content/keys/xdrawoffset.applybracketheight.md) | `no` | Another name of `XDrawOffset.ApplyBracketWidth`. | Phobos |
| [`XDrawOffset.ApplyBracketWidth`](../manual/content/keys/xdrawoffset.applybracketwidth.md) | `no` | Whether the animation is drawn at the right side of the selection bracket of its object. | Phobos |
| [`XDrawOffset.BracketAdjust`](../manual/content/keys/xdrawoffset.bracketadjust.md) | `0` | The pixels that are added to the place given by `XDrawOffset.ApplyBracketWidth`. | Phobos |
| [`XDrawOffset.BracketAdjust.Buildings`](../manual/content/keys/xdrawoffset.bracketadjust.buildings.md) | ``XDrawOffset.BracketAdjust`` | The `XDrawOffset.BracketAdjust` on structures. | Phobos |
| [`XDrawOffset.InvertBracketShift`](../manual/content/keys/xdrawoffset.invertbracketshift.md) | `no` | Whether `XDrawOffset.ApplyBracketWidth` takes the left side. | Phobos |
| [`YDrawOffset.ApplyBracketHeight`](../manual/content/keys/ydrawoffset.applybracketheight.md) | `no` | Whether the animation is drawn at the top of the selection bracket of its object. | Phobos |
| [`YDrawOffset.BracketAdjust`](../manual/content/keys/ydrawoffset.bracketadjust.md) | `0` | The pixels that are added to the place given by `YDrawOffset.ApplyBracketHeight`. | Phobos |
| [`YDrawOffset.BracketAdjust.Buildings`](../manual/content/keys/ydrawoffset.bracketadjust.buildings.md) | ``YDrawOffset.BracketAdjust`` | The `YDrawOffset.BracketAdjust` on structures. | Phobos |
| [`YDrawOffset.InvertBracketShift`](../manual/content/keys/ydrawoffset.invertbracketshift.md) | `no` | Whether `YDrawOffset.ApplyBracketHeight` counts for brackets that are moved down instead of up. | Phobos |

### BuildingType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AircraftDockingDir.DefaultToPoseDir`](../manual/content/keys/aircraftdockingdir.defaulttoposedir--buildingtype.md) | the value of `AircraftDockingDir.DefaultToPoseDir` in `[AudioVisual]` | Whether an aircraft on a dock of this structure without AircraftDockingDir faces `PoseDir`. | Phobos |
| [`DockUnloadCell`](../manual/content/keys/dockunloadcell.md) | The last foundation column, in the middle row, which is 3,1 for a 4 by 3 foundation | The foundation cell where a harvester stops before it unloads at this refinery. | Ares |
| [`DockUnloadFacing`](../manual/content/keys/dockunloadfacing.md) | `East` | The facing a harvester turns to as it unloads at this refinery. | Ares |
| [`IsAnimDelayedBurst`](../manual/content/keys/isanimdelayedburst.md) | `yes` | Whether every shot of a burst waits for the firing animation of this structure. | Phobos |
| [`Refinery.UseNormalActiveAnim`](../manual/content/keys/refinery.usenormalactiveanim.md) | `no` | Whether this refinery plays its `ActiveAnim` keys like any other structure. | Phobos |
| [`RoofProductionAnim`](../manual/content/keys/roofproductionanim.md) | the value of `ProductionAnim` | The animation this factory plays as a unit leaves through its roof. | Phobos |
| [`RoofProductionAnimDamaged`](../manual/content/keys/roofproductionanimdamaged.md) | the value of `RoofProductionAnim` | The version of RoofProductionAnim for a damaged factory. | Phobos |
| [`RoofProductionAnimGarrisoned`](../manual/content/keys/roofproductionanimgarrisoned.md) | the damaged or plain version | The version of RoofProductionAnim for a garrisoned factory. | Phobos |
| [`RoofProductionAnimPowered`](../manual/content/keys/roofproductionanimpowered.md) | the value of `ProductionAnimPowered` | Whether RoofProductionAnim stops without power. | Phobos |
| [`RoofProductionAnimPoweredEffect`](../manual/content/keys/roofproductionanimpoweredeffect.md) | the value of `ProductionAnimPoweredEffect` | Whether RoofProductionAnim counts as a power effect. | Phobos |
| [`RoofProductionAnimPoweredLight`](../manual/content/keys/roofproductionanimpoweredlight.md) | the value of `ProductionAnimPoweredLight` | Whether RoofProductionAnim is removed without power. | Phobos |
| [`RoofProductionAnimPoweredSpecial`](../manual/content/keys/roofproductionanimpoweredspecial.md) | the value of `ProductionAnimPoweredSpecial` | Whether RoofProductionAnim needs the special power of its factory. | Phobos |
| [`RoofProductionAnimX`](../manual/content/keys/roofproductionanimx.md) | the value of `ProductionAnimX` | The horizontal position of RoofProductionAnim, in pixels. | Phobos |
| [`RoofProductionAnimY`](../manual/content/keys/roofproductionanimy.md) | the value of `ProductionAnimY` | The vertical position of RoofProductionAnim, in pixels. | Phobos |
| [`RoofProductionAnimYSort`](../manual/content/keys/roofproductionanimysort.md) | the value of `ProductionAnimYSort` | The sorting offset of RoofProductionAnim. | Phobos |
| [`RoofProductionAnimZAdjust`](../manual/content/keys/roofproductionanimzadjust.md) | the value of `ProductionAnimZAdjust` | The depth offset of RoofProductionAnim. | Phobos |
| [`ZShapePointMove.OnBuildup`](../manual/content/keys/zshapepointmove.onbuildup.md) | `no` | Whether `ZShapePointMove` also applies while this structure is built or sold. | Phobos |

### BulletType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`LaserTrail.Types`](../manual/content/keys/lasertrail.types--bullettype.md) | `none` | The laser trail types a projectile draws, from its art section. | Phobos |

### InfantryType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`DeployedPrimaryFireFLH`](../manual/content/keys/deployedprimaryfireflh--infantrytype.md) | The PrimaryFireFLH of the type applies | Primary firing offset used while the infantry is deployed. | Phobos |
| [`DeployedSecondaryFireFLH`](../manual/content/keys/deployedsecondaryfireflh--infantrytype.md) | The SecondaryFireFLH of the type applies | Secondary firing offset used while the infantry is deployed. | Phobos |
| [`PronePrimaryFireFLH`](../manual/content/keys/proneprimaryfireflh--infantrytype.md) | The PrimaryFireFLH of the type applies | Primary firing offset used while the infantry is prone. | Phobos |
| [`ProneSecondaryFireFLH`](../manual/content/keys/pronesecondaryfireflh--infantrytype.md) | The SecondaryFireFLH of the type applies | Secondary firing offset used while the infantry is prone. | Phobos |

### LaserTrailType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`CloakVisible`](../manual/content/keys/cloakvisible--lasertrailtype.md) | `no` | With yes, a cloaked object still draws this trail. | Phobos |
| [`CloakVisible.DetectedOnly`](../manual/content/keys/cloakvisible.detectedonly--lasertrailtype.md) | `no` | With yes, a CloakVisible trail on a cloaked enemy shows only where the player's sensors reach. | Phobos |
| [`Color`](../manual/content/keys/color--lasertrailtype.md) | `255,0,0` | Color scheme for a projectile, house, or Tiberium type; the multiplayer setting holds the index of the player's preferred color. | Phobos |
| [`DrawType`](../manual/content/keys/drawtype--lasertrailtype.md) | `laser` | How the trail is drawn: laser, ebolt or radbeam. | Phobos |
| [`FadeDuration`](../manual/content/keys/fadeduration--lasertrailtype.md) | `64` | The frames each segment of the trail takes to fade out. | Phobos |
| [`IgnoreVertical`](../manual/content/keys/ignorevertical--lasertrailtype.md) | `no` | With yes, a segment that moved mostly up or down is not drawn. | Phobos |
| [`IsHouseColor`](../manual/content/keys/ishousecolor--lasertrailtype.md) | `no` | Draws a weapon's laser, or a laser trail, in the house laser color. | Phobos |
| [`IsIntense`](../manual/content/keys/isintense--lasertrailtype.md) | `no` | With yes, the trail starts twice as bright, as a supported Prism Tower's beam does. | Phobos |
| [`SegmentLength`](../manual/content/keys/segmentlength--lasertrailtype.md) | `128` | The distance in leptons an object moves before its trail lays the next segment. | Phobos |
| [`Thickness`](../manual/content/keys/thickness--lasertrailtype.md) | `4` | How many pairs of lines out from its path the trail is drawn with. | Phobos |

### Object types

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AltCameoPCX`](../manual/content/keys/altcameopcx.md) | (none) | The PCX picture drawn as an object's sidebar cameo in place of its alternate cameo. | Ares |
| [`CameoPalette`](../manual/content/keys/cameopalette.md) | `CAMEO.PAL` | The palette file an object's sidebar cameo is drawn with. | Ares |
| [`CameoPCX`](../manual/content/keys/cameopcx.md) | (none) | The PCX picture drawn as an object's sidebar cameo instead of its `Cameo=` shape. | Ares |
| [`Palette`](../manual/content/keys/palette--aircrafttype.md) | none, so the object uses the palette of its house colour | The palette file this object type is drawn with. | Ares |

### OverlayType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Palette`](../manual/content/keys/palette--overlaytype.md) | `none` | The palette that the overlay is drawn with. | Ares |

### TechnoType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`BarrelOffset`](../manual/content/keys/barreloffset.md) | `0` | How far the first barrel is to the left of the middle of its turret, in leptons. | Phobos |
| [`BarrelOverTurret`](../manual/content/keys/barreloverturret.md) | by the facing of the turret | Whether the barrels are drawn over the turret. | Phobos |
| [`BurstPerTurret`](../manual/content/keys/burstperturret.md) | `0` | The shots of a burst each turret fires before the next one goes on. | Phobos |
| [`ExtraBarrelCount`](../manual/content/keys/extrabarrelcount.md) | `0` | The number of barrels of each turret beside the first. | Phobos |
| [`ExtraTurretCount`](../manual/content/keys/extraturretcount.md) | `0` | The number of turrets of a voxel vehicle beside its own. | Phobos |
| [`FireUp`](../manual/content/keys/fireup--technotype.md) | The vehicle fires as its firing sequence starts | The frame of the firing sequence on which a vehicle with a shape fires. | Phobos |
| [`FireUp.ResetInRetarget`](../manual/content/keys/fireup.resetinretarget.md) | `yes` | Whether a vehicle with `FireUp` starts its firing sequence again when it gets another target. | Phobos |
| [`OnlyUseLandSequences`](../manual/content/keys/onlyuselandsequences--technotype.md) | the value in `[General]` | Whether a soldier that swims keeps its land sequences in water. | Phobos |
| [`SecondaryFireSequenceLandOnly`](../manual/content/keys/secondaryfiresequencelandonly--technotype.md) | the value in `[General]` | Whether a swimming soldier fires its second weapon with its swimming attack, not with `SecondaryFire`. | Phobos |
| [`ShadowIndex.Frame`](../manual/content/keys/shadowindex.frame.md) | `0` | The frame of the HVA file in which `ShadowIndex` casts its shadow. | Phobos |
| [`ShadowIndices`](../manual/content/keys/shadowindices.md) | ``ShadowIndex`` | The sections of a voxel that cast its shadow. | Phobos |
| [`ShadowIndices.Frame`](../manual/content/keys/shadowindices.frame.md) | `-1` | The frame of the HVA file for each section of `ShadowIndices`. | Phobos |
| [`TurretShadow`](../manual/content/keys/turretshadow.md) | `DrawTurretShadow` in `[AudioVisual]` | Whether the turrets of the vehicle have shadows. | Phobos |

### TerrainType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Palette`](../manual/content/keys/palette--terraintype.md) | the palette of the tile the object stands on | The palette file a terrain object of this type is drawn with. | Ares |

### UnitType

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`StartTurretFrame`](../manual/content/keys/startturretframe.md) | 8 × WalkFrames, counted from frame 0, whatever Facings holds | The frame a shape-drawn vehicle's turret artwork begins at. | OpenYR |
| [`TurretFacings`](../manual/content/keys/turretfacings.md) | `32` | The number of facings a shape-drawn vehicle's turret artwork is cut into. | OpenYR |

## Client settings

Example:

```ini
[Options]
InterfaceStyle=Modern
MenuStyle=Classic
SidebarRows=4
SyncLog=no
PacketLog=no
EvenPacing=no

[Video]
InterfaceScale=Auto
RenderFrameRate=60
SystemCursor=no
```

### [Audio]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`CustomMusic`](../manual/content/keys/custommusic--client-settings.md) | `Both` | `CustomMusic=` in the `[Audio]` section of `RA2MD.INI` chooses which tracks the music list offers. | OpenYR |
| [`DuckEffects`](../manual/content/keys/duckeffects--client-settings.md) | `yes` | `DuckEffects=yes` in the `[Audio]` section of `RA2MD.INI` turns the sound effects down by about 4 dB while EVA or a taunt speaks, or while a unit answers the player, such as a ... | OpenYR |
| [`LobbyAlerts`](../manual/content/keys/lobbyalerts--client-settings.md) | `On` | Plays a sound, and flashes the taskbar button, when something happens in a multiplayer lobby. | OpenYR |
| [`MasterVolume`](../manual/content/keys/mastervolume--client-settings.md) | `1` | The volume of all sound, as a fraction from 0 to 1. | OpenYR |
| [`MovieVolume`](../manual/content/keys/movievolume.md) | Depends; see the page | The volume of the sound in movies, as a fraction from 0 to 1. | OpenYR |
| [`Mute`](../manual/content/keys/mute--client-settings.md) | `no` | Silences all sound and keeps the volume levels. | OpenYR |
| [`SoundMix`](../manual/content/keys/soundmix--client-settings.md) | `Modern` | `SoundMix=` in the `[Audio]` section of `RA2MD.INI` picks how the game mixes its sounds. | OpenYR |
| [`UnitVoiceVolume`](../manual/content/keys/unitvoicevolume.md) | Depends; see the page | The volume of unit and building voice replies, as a fraction from 0 to 1. | OpenYR |

### [Debug]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`HangSeconds`](../manual/content/keys/hangseconds.md) | `5` | How long the main thread may go without handling messages before the game reports a hang. Zero turns the check off. | OpenYR |

### [Intro]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`PlayIntro`](../manual/content/keys/playintro.md) | `yes` | Controls the one-time `EVA.VQA` startup movie. | OpenTS |

### [MultiPlayer]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`CustomColor`](../manual/content/keys/customcolor--multiplayer-settings.md) | `0` | The value is a free color packed into one number: bit 24 marks it as a free color, bits 16 to 23 hold the hue, bits 8 to 15 the saturation and bits 0 to 7 the value. | OpenYR |

### [Options]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AirstrikeRechargeCue`](../manual/content/keys/airstrikerechargecue--client-settings.md) | `yes` | Shows when the player's airstrike call is refused because the airstrike is recharging. | OpenYR |
| [`AnnouncerText`](../manual/content/keys/announcertext.md) | `no` | Writes the announcer's lines among the messages at the top left of the map. | OpenYR |
| [`AutoSaveInterval`](../manual/content/keys/autosaveinterval.md) | `10800` | The old, frame-counted form of AutoSaveMinutes, still read once from an older settings file. | OpenTS |
| [`AutoSaveMinutes`](../manual/content/keys/autosaveminutes.md) | `10` | How many minutes of play pass between one automatic save and the next, or zero for none; the host's value counts for every player of a match. | OpenYR |
| [`AutoSaveObjectives`](../manual/content/keys/autosaveobjectives.md) | `yes` | Saves a campaign mission each time an objective is completed. | OpenYR |
| [`BitmapSystemFont`](../manual/content/keys/bitmapsystemfont--client-settings.md) | `no` | `BitmapSystemFont=yes` draws the lists, text boxes, tooltips, hotkey fields and group headings of the game's screens in the fixed-size bitmap face that Windows ships, the face the ... | OpenTS |
| [`BlockedPlacementCross`](../manual/content/keys/blockedplacementcross--client-settings.md) | `yes` | Draws a white cross over each cell where the building being placed cannot go. | OpenYR |
| [`ClassicGameSpeeds`](../manual/content/keys/classicgamespeeds--client-settings.md) | `no` | `ClassicGameSpeeds=yes` makes a campaign mission and a skirmish run at the frame lengths of Yuri's Revenge's own single player game. | OpenYR |
| [`CombatSelectionFirst`](../manual/content/keys/combatselectionfirst--client-settings.md) | `no` | Whether a selection box or Select View that holds combat units leaves out the unarmed ones. | OpenYR |
| [`DebugMode`](../manual/content/keys/debugmode--client-settings.md) | `no` | `DebugMode=yes` turns on the debug cheat commands for single-player games, which are campaign and skirmish games. | OpenYR |
| [`EvenPacing`](../manual/content/keys/evenpacing--client-settings.md) | `no` | `EvenPacing=yes` makes a network match smoother when the players' PCs do not run at exactly the same speed. | OpenYR |
| [`FlatPlacementGrid`](../manual/content/keys/flatplacementgrid--client-settings.md) | `yes` | Whether the squares that show where a building can go are drawn flat in the modern interface style. | OpenYR |
| [`GlyphFallback`](../manual/content/keys/glyphfallback--client-settings.md) | `yes` | Draws characters the game font lacks from a font installed on the computer. | OpenYR |
| [`HudFramework`](../manual/content/keys/hudframework--client-settings.md) | `no` | `HudFramework=yes` draws the superweapon and mission timers, the messages, the frame rate counts, the command bar and the build panel from interface documents instead of with ... | OpenYR |
| [`HudScale`](../manual/content/keys/hudscale--client-settings.md) | `100` | `HudScale=` sets the size of the modern build panel, the command bar and the superweapon timers in percent of the size the `InterfaceScale` gives them, from 50 to 200. | OpenYR |
| [`HudSeparateParts`](../manual/content/keys/hudseparateparts--client-settings.md) | `no` | `HudSeparateParts=yes` lets each of the four parts of the modern build panel be moved, sized, faded and hidden on its own: the buttons in `[HudButtonRow]`, the radar in ... | OpenYR |
| [`InterfaceStyle`](../manual/content/keys/interfacestyle--client-settings.md) | `Modern` | `InterfaceStyle=` chooses how the in-game interface is laid out. | OpenYR |
| [`KeepMoviesPlaying`](../manual/content/keys/keepmoviesplaying--client-settings.md) | `no` | Lets a movie go on playing while the game window is out of focus. | OpenYR |
| [`LiveMenuBackground`](../manual/content/keys/livemenubackground.md) | `yes` | Keeps the battlefield moving behind the in-game menus of a multiplayer match. | OpenYR |
| [`MenuStyle`](../manual/content/keys/menustyle--client-settings.md) | `Modern` | `MenuStyle=` chooses how the menus look. | OpenYR |
| [`MessageSize`](../manual/content/keys/messagesize--client-settings.md) | `0` | `MessageSize=` sets the size of the messages at the top left of the map in percent of the size the `InterfaceScale` gives the game's font, from 50 to 200. | OpenYR |
| [`MinimapRightClick`](../manual/content/keys/minimaprightclick.md) | `no` | Lets a right click on the minimap move the view in the Modern control scheme. | OpenYR |
| [`Mods`](../manual/content/keys/mods--client-settings.md) | The list in `Mods=` under `[Paths]` in `OPENTS.INI`, or no mods when that file gives none | The mods this player starts the game with, in the order they are read. | OpenYR |
| [`OriginalGameFont`](../manual/content/keys/originalgamefont--client-settings.md) | `yes` | Draws the game's text with the font Yuri's Revenge ships, even when a mod ships a font of its own. | OpenYR |
| [`PacketLog`](../manual/content/keys/packetlog--client-settings.md) | `no` | `PacketLog=yes` records when each packet, game frame and wait of a network match happens, as the `-PACKETLOG` command-line switch does. | OpenYR |
| [`ParallelPaths`](../manual/content/keys/parallelpaths--client-settings.md) | `no` | `ParallelPaths=yes` searches the paths of walking and driving units in batches on several processor threads, which shortens the longest frames when many units ask for a path at ... | OpenYR |
| [`PathThreads`](../manual/content/keys/paththreads--client-settings.md) | `0` | `PathThreads` is the number of processor threads that search paths while `ParallelPaths` is on, from 1 to 32. | OpenYR |
| [`PerfLog`](../manual/content/keys/perflog--client-settings.md) | `no` | `PerfLog=yes` writes timing and count lines to the debug log once a second. | OpenYR |
| [`PrioritySelectionFiltering`](../manual/content/keys/priorityselectionfiltering--client-settings.md) | `yes` | Whether a drag selection leaves out LowSelectionPriority objects when it caught others. | Phobos |
| [`RecordReplays`](../manual/content/keys/recordreplays.md) | `no` | Records each skirmish and multiplayer match so that it can be played back. | OpenYR |
| [`ReduceMotion`](../manual/content/keys/reducemotion--client-settings.md) | `no` | `ReduceMotion=yes` shows the modern build panel's alerts without movement. | OpenYR |
| [`ScreenShake`](../manual/content/keys/screenshake--client-settings.md) | `yes` | `ScreenShake=yes` shakes the picture when a warhead or an ion blast detonates. | OpenYR |
| [`ScriptedCameraZoom`](../manual/content/keys/scriptedcamerazoom.md) | `yes` | Zooms the map to the scene height while a scripted scene takes the input or moves the camera. | OpenYR |
| [`SettingsRevision`](../manual/content/keys/settingsrevision--client-settings.md) | `0` | Marks which defaults a settings file was written with. | OpenYR |
| [`ShiftQueueCount`](../manual/content/keys/shiftqueuecount--client-settings.md) | `5` | `ShiftQueueCount=` sets how many units one Shift-click on a unit or infantry cameo queues. | OpenYR |
| [`ShowSidebarCounters`](../manual/content/keys/showsidebarcounters--client-settings.md) | `no` | `ShowSidebarCounters=yes` shows the power surplus and the harvesters at work beside the credits. | OpenYR |
| [`SidebarOpacity`](../manual/content/keys/sidebaropacity--client-settings.md) | `40` | `SidebarOpacity=` sets how solid the modern build panel's background is, as a whole number of percent from 0 to 100. | OpenYR |
| [`SidebarRows`](../manual/content/keys/sidebarrows--client-settings.md) | `4` | `SidebarRows=` sets how many rows of cameos the modern build panel shows at once. | OpenYR |
| [`SidebarSorting`](../manual/content/keys/sidebarsorting.md) | `yes` | Keeps each sidebar strip in a fixed order. | OpenTS |
| [`SimulateWhileUnfocused`](../manual/content/keys/simulatewhileunfocused.md) | `no` | Keeps a campaign or skirmish running while another program has the focus. | OpenTS |
| [`SpectatorPage`](../manual/content/keys/spectatorpage--client-settings.md) | `Basic` | `SpectatorPage=` names the page of the table of players that a spectator, or a person who watches a replay, sees in the modern interface style: `None`, `Basic`, `Economy` ... | OpenYR |
| [`SupportPowersTab`](../manual/content/keys/supportpowerstab--client-settings.md) | `yes` | `SupportPowersTab=yes` lists superweapons and support powers on a fifth sidebar tab of their own, instead of on the defense tab. | OpenYR |
| [`SyncLog`](../manual/content/keys/synclog--client-settings.md) | `no` | `SyncLog=yes` writes the frame check value to the debug log on every game frame, as the `-SYNCLOG` command-line switch does. | OpenYR |
| [`TextBackgroundColor`](../manual/content/keys/textbackgroundcolor--client-settings.md) | `12` | `TextBackgroundColor` is the palette index drawn behind every character of the in-game message list and of the line being typed. | OpenTS |

### [Phobos]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`CampaignDefaultGameSpeed`](../manual/content/keys/campaigndefaultgamespeed--client-settings.md) | `-1` | Game speed number (0 to 6) that campaign missions start at. | Phobos |
| [`ShowBriefing`](../manual/content/keys/showbriefing--client-settings.md) | `yes` | Shows the briefing dialog when the singleplayer mission starts. | Phobos |

### [Video]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Brightness`](../manual/content/keys/brightness--client-settings.md) | `100` | `Brightness=` sets the brightness of the picture as a whole number of percent. | OpenYR |
| [`ColorBlindMode`](../manual/content/keys/colorblindmode--client-settings.md) | `Off` | `ColorBlindMode=` chooses a colour-blind correction for the picture the game shows. | OpenYR |
| [`ColorBlindStrength`](../manual/content/keys/colorblindstrength--client-settings.md) | `100` | `ColorBlindStrength=` sets how much of the `ColorBlindMode` correction applies, as a whole number of percent. | OpenYR |
| [`CursorScale`](../manual/content/keys/cursorscale.md) | `0` | How many times larger than its artwork the mouse pointer is drawn. | OpenTS |
| [`EffectsOverBuildings`](../manual/content/keys/effectsoverbuildings--client-settings.md) | `yes` | Draws an explosion, fire, gas or smoke on a building in full. | OpenYR |
| [`EmissiveDebugView`](../manual/content/keys/emissivedebugview.md) | `no` | Shows the emissive masks in place of the art, even without HDR output. | OpenYR |
| [`FastestGpu`](../manual/content/keys/fastestgpu--client-settings.md) | `yes` | `FastestGpu=yes` draws the game on the graphics card that Windows ranks fastest. | OpenYR |
| [`FrameRateLimit`](../manual/content/keys/frameratelimit.md) | `-1` | The most presents per second the game makes. Zero is unlimited. | OpenYR |
| [`Fullscreen`](../manual/content/keys/fullscreen.md) | `yes` | Whether the game covers the whole screen instead of running in a resizable window. | OpenTS |
| [`Gamma`](../manual/content/keys/gamma--client-settings.md) | `1.0` | `Gamma=` sets the exponent of the curve the picture's light follows, as a number. | OpenYR |
| [`GpuBlitGrouping`](../manual/content/keys/gpublitgrouping--client-settings.md) | `yes` | `GpuBlitGrouping=yes`, the default, makes a map picture that the graphics card draws (`GpuRender=yes`) draw its shapes and shadows each in runs, and with `GpuVoxels=yes` also the ... | OpenYR |
| [`GpuKeptDraws`](../manual/content/keys/gpukeptdraws--client-settings.md) | `yes` | `GpuKeptDraws=yes`, the default, makes a map picture drawn with `GpuRender=yes` reuse what the picture before drew for a soldier, vehicle, animation or animated terrain object ... | OpenYR |
| [`GpuKeptFrames`](../manual/content/keys/gpukeptframes--client-settings.md) | `yes` | `GpuKeptFrames=yes`, the default, makes a map picture drawn with `GpuRender=yes` take each shape frame from the copy the graphics card already holds without comparing that copy ... | OpenYR |
| [`GpuTerrain`](../manual/content/keys/gputerrain--client-settings.md) | `no` | `GpuTerrain=yes` makes the graphics card keep its own copy of the map view's ground picture and its depths: the ground, smudges, overlays, terrain objects, tile shadows and still ... | OpenYR |
| [`GpuVoxelBatching`](../manual/content/keys/gpuvoxelbatching--client-settings.md) | `yes` | `GpuVoxelBatching=yes`, the default, makes a map picture with `GpuVoxels=yes` send the vehicles and aircraft that follow each other in the picture to the graphics card in shared ... | OpenYR |
| [`GpuVoxelCloak`](../manual/content/keys/gpuvoxelcloak--client-settings.md) | `Translucent` | `GpuVoxelCloak=Ripple` makes `GpuVoxels=yes` draw an object in the last stage of cloaking, as the game shows it to other players, with a distortion: the picture under the object ... | OpenYR |
| [`GpuVoxelCull`](../manual/content/keys/gpuvoxelcull--client-settings.md) | `yes` | `GpuVoxelCull=yes`, the default, makes `GpuVoxels=yes` leave out the voxels inside a solid model that the voxels in front of them cover, which leaves the picture unchanged. | OpenYR |
| [`GpuVoxelLayerDepth`](../manual/content/keys/gpuvoxellayerdepth--client-settings.md) | `Shared` | `GpuVoxelLayerDepth=` sets how the voxel layers of one object hide each other when `GpuVoxels=yes` draws it. | OpenYR |
| [`GpuVoxels`](../manual/content/keys/gpuvoxels--client-settings.md) | `no` | `GpuVoxels=yes` draws vehicles, aircraft, their shadows, voxel animations and voxel bullets from their voxels on the GPU, including vehicles with a voxel turret and barrel ... | OpenYR |
| [`GpuVoxelScale`](../manual/content/keys/gpuvoxelscale--client-settings.md) | `0` | `GpuVoxelScale=` sets how many times finer than the map's own pixels the GPU draws the map view, from 1 to 4. | OpenYR |
| [`GpuVoxelSmooth`](../manual/content/keys/gpuvoxelsmooth--client-settings.md) | `no` | `GpuVoxelSmooth=yes` turns the vehicles and aircraft that `GpuVoxels` draws on the GPU, and their shadows, to their exact facing, instead of to the nearest of the 32 facings the ... | OpenYR |
| [`GpuVoxelSubpixel`](../manual/content/keys/gpuvoxelsubpixel--client-settings.md) | `no` | `GpuVoxelSubpixel=yes` places the moving objects that `GpuVoxels` draws on the GPU by screen pixels instead of map pixels while the view is zoomed in. | OpenYR |
| [`GpuVoxelVisibleSets`](../manual/content/keys/gpuvoxelvisiblesets--client-settings.md) | `yes` | `GpuVoxelVisibleSets=yes`, the default, makes `GpuVoxels=yes` draw a voxel object that keeps its angle from only the voxels that show at that angle, which is faster and leaves the ... | OpenYR |
| [`HDRHighlights`](../manual/content/keys/hdrhighlights.md) | `Enhanced` | Whether light sources may be drawn brighter than paper white on HDR output. | OpenYR |
| [`HDROutput`](../manual/content/keys/hdroutput--client-settings.md) | `Automatic` | `HDROutput=` chooses whether the game sends its picture to the display as HDR10. | OpenYR |
| [`HDRPaperWhite`](../manual/content/keys/hdrpaperwhite--client-settings.md) | `Auto` | `HDRPaperWhite=` sets the brightness, in nits, at which SDR white is drawn when HDR output is on. | OpenYR |
| [`HDRPeakBrightness`](../manual/content/keys/hdrpeakbrightness--client-settings.md) | `Auto` | `HDRPeakBrightness=` sets the highest brightness, in nits, that HDR output draws. | OpenYR |
| [`IntegerScaling`](../manual/content/keys/integerscaling.md) | `no` | Whether the picture is only ever enlarged by whole multiples. | OpenTS |
| [`InterfaceScale`](../manual/content/keys/interfacescale--client-settings.md) | `Auto` | `InterfaceScale=` sets how many times larger than its original size the in-game interface is drawn: the sidebar and its cameos, the radar, the top tabs, the command bar, tooltips ... | OpenYR |
| [`PerfOverlay`](../manual/content/keys/perfoverlay--client-settings.md) | `Off` | `PerfOverlay=` in the `[Video]` section of `RA2MD.INI` shows the performance overlay over the top left of the map view during a game. | OpenYR |
| [`Renderer`](../manual/content/keys/renderer.md) | `0` | Which graphics interface the game draws through, as a number. | OpenTS |
| [`RenderFrameRate`](../manual/content/keys/renderframerate.md) | `-1` | The most extra pictures per second the game draws between game frames. | OpenYR |
| [`RenderItems`](../manual/content/keys/renderitems--client-settings.md) | `yes` | `RenderItems=yes`, the default, makes the game copy what the drawing of each terrain object and animation reads, such as its place, frame and lighting, into a render item at the ... | OpenYR |
| [`RenderThread`](../manual/content/keys/renderthread--client-settings.md) | `no` | `RenderThread=yes` runs the graphics device on a thread of its own, so a slow draw or present does not hold up the game. | OpenYR |
| [`ScaleMode`](../manual/content/keys/scalemode.md) | `PixelArt` | How the picture is filtered when it is scaled into the window. | OpenTS |
| [`ShadowStacking`](../manual/content/keys/shadowstacking--client-settings.md) | `yes` | `ShadowStacking=yes` darkens the ground again under each shadow that overlaps another, as the original game does: eight Kirovs over one spot leave the ground nearly black. | OpenYR |
| [`ShowFPS`](../manual/content/keys/showfps--client-settings.md) | `no` | `ShowFPS=yes` draws two counts in the top-left corner of the game view: | OpenYR |
| [`ShowFrameGraph`](../manual/content/keys/showframegraph--client-settings.md) | `no` | `ShowFrameGraph=yes` draws a graph of recent frame times under the `ShowFPS` counts. | OpenYR |
| [`SteadyVoxelPlacement`](../manual/content/keys/steadyvoxelplacement--client-settings.md) | `yes` | `SteadyVoxelPlacement=yes` places each voxel picture, such as a vehicle or aircraft and its shadow, on a whole pixel. | OpenYR |
| [`StockArtFixes`](../manual/content/keys/stockartfixes--client-settings.md) | `yes` | `StockArtFixes=yes` fills in art keys that the stock art file leaves out or comments out, and removes voxels from stock voxel files that hold a mistake, so that stock art the ... | OpenYR |
| [`SystemCursor`](../manual/content/keys/systemcursor--client-settings.md) | `yes` | `SystemCursor=yes` shows the Windows mouse pointer wherever the game would show its green arrow: over its menus and dialogs, and wherever no battlefield pointer is up. | OpenTS |
| [`VSync`](../manual/content/keys/vsync.md) | `yes` | Whether the renderer waits for the display's refresh before showing a finished frame. | OpenTS |
| [`WindowHeight`](../manual/content/keys/windowheight.md) | `-1` | The height of the drawable area of the game window, in pixels. | OpenTS |
| [`WindowWidth`](../manual/content/keys/windowwidth.md) | `-1` | The width of the drawable area of the game window, in pixels. | OpenTS |
| [`ZoomOutView`](../manual/content/keys/zoomoutview--client-settings.md) | `Original` | `ZoomOutView=` in the `[Video]` section of `RA2MD.INI` sets how much map the mouse wheel shows at its furthest zoom out. | OpenYR |

## UI.INI

### [Colors]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Count`](../manual/content/keys/count--ui-controls.md) | `8` | The number of player colors the lobbies offer, set in the UI file's `[Colors]` section. | Ares |

### [Ingame]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AlwaysShowActionLines`](../manual/content/keys/alwaysshowactionlines.md) | `no` | Keeps a selected object's action lines drawn for as long as it stays selected. | OpenTS |
| [`MovementLineColor`](../manual/content/keys/movementlinecolor.md) | `0,170,0` | The color of the movement line, as red, green and blue from 0 to 255. | OpenTS |
| [`MovementLineDashed`](../manual/content/keys/movementlinedashed.md) | `no` | Draws the movement line as dashes rather than a solid line. | OpenTS |
| [`MovementLineDropShadow`](../manual/content/keys/movementlinedropshadow.md) | `no` | Draws a shadow below the movement line. | OpenTS |
| [`MovementLineDropShadowColor`](../manual/content/keys/movementlinedropshadowcolor.md) | `0,0,0` | The color of the shadow below the movement line, as red, green and blue from 0 to 255. | OpenTS |
| [`MovementLineThick`](../manual/content/keys/movementlinethick.md) | `no` | Draws the movement line two rows high. | OpenTS |
| [`NavComQueueLineColor`](../manual/content/keys/navcomqueuelinecolor.md) | `74,77,255` | The color of the queued-destination lines, as red, green and blue from 0 to 255. | OpenTS |
| [`NavComQueueLineDashed`](../manual/content/keys/navcomqueuelinedashed.md) | `no` | Draws the queued-destination lines as dashes rather than solid lines. | OpenTS |
| [`NavComQueueLineDropShadow`](../manual/content/keys/navcomqueuelinedropshadow.md) | `no` | Draws a shadow below the queued-destination lines. | OpenTS |
| [`NavComQueueLineDropShadowColor`](../manual/content/keys/navcomqueuelinedropshadowcolor.md) | `0,0,0` | The color of the shadow below the queued-destination lines, as red, green and blue from 0 to 255. | OpenTS |
| [`NavComQueueLineThick`](../manual/content/keys/navcomqueuelinethick.md) | `no` | Draws the queued-destination lines two rows high. | OpenTS |
| [`ShowNavComQueueLines`](../manual/content/keys/shownavcomqueuelines.md) | `yes` | Draws the destinations queued behind a selected object's movement line as further lines. | OpenTS |
| [`TargetLaserColor`](../manual/content/keys/targetlasercolor.md) | `173,0,0` | The color of the sighting laser, as red, green and blue from 0 to 255. | OpenTS |
| [`TargetLaserDashed`](../manual/content/keys/targetlaserdashed.md) | `yes` | Draws the sighting laser as dashes rather than a solid line. | OpenTS |
| [`TargetLaserDropShadow`](../manual/content/keys/targetlaserdropshadow.md) | `no` | Draws a shadow below the sighting laser. | OpenTS |
| [`TargetLaserDropShadowColor`](../manual/content/keys/targetlaserdropshadowcolor.md) | `0,0,0` | The color of the shadow below the sighting laser, as red, green and blue from 0 to 255. | OpenTS |
| [`TargetLaserThick`](../manual/content/keys/targetlaserthick.md) | `no` | Draws the sighting laser two rows high. | OpenTS |
| [`TargetLaserTime`](../manual/content/keys/targetlasertime.md) | `15` | Frames the sighting laser stays drawn after a vehicle fires. | OpenTS |
| [`TargetLineColor`](../manual/content/keys/targetlinecolor.md) | `173,0,0` | The color of the target line, as red, green and blue from 0 to 255. | OpenTS |
| [`TargetLineDashed`](../manual/content/keys/targetlinedashed.md) | `no` | Draws the target line as moving dashes. | OpenTS |
| [`TargetLineDropShadow`](../manual/content/keys/targetlinedropshadow.md) | `no` | Draws a shadow below the target line. | OpenTS |
| [`TargetLineDropShadowColor`](../manual/content/keys/targetlinedropshadowcolor.md) | `0,0,0` | The color of the shadow below the target line, as red, green and blue from 0 to 255. | OpenTS |
| [`TargetLineThick`](../manual/content/keys/targetlinethick.md) | `no` | Draws the target line two rows high. | OpenTS |

### [Pips]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`AircraftGroupNumberOffset`](../manual/content/keys/aircraftgroupnumberoffset.md) | `-4,-36` | Where a selected aircraft whose type has no pips prints its control group number. | OpenTS |
| [`AircraftWithPipGroupNumberOffset`](../manual/content/keys/aircraftwithpipgroupnumberoffset.md) | `-4,-36` | Where a selected aircraft whose type has pips prints its control group number. | OpenTS |
| [`BuildingGroupNumberOffset`](../manual/content/keys/buildinggroupnumberoffset.md) | `-4,-36` | Where a selected structure whose type has no pips prints its control group number. | OpenTS |
| [`BuildingWithPipGroupNumberOffset`](../manual/content/keys/buildingwithpipgroupnumberoffset.md) | `-4,-36` | Where a selected structure whose type has pips prints its control group number. | OpenTS |
| [`InfantryGroupNumberOffset`](../manual/content/keys/infantrygroupnumberoffset.md) | `-4,-39` | Where a selected infantry unit whose type has no pips prints its control group number. | OpenTS |
| [`InfantryWithPipGroupNumberOffset`](../manual/content/keys/infantrywithpipgroupnumberoffset.md) | `-4,-39` | Where a selected infantry unit whose type has pips prints its control group number. | OpenTS |
| [`UnitGroupNumberOffset`](../manual/content/keys/unitgroupnumberoffset.md) | `-4,-36` | Where a selected vehicle whose type has no pips prints its control group number. | OpenTS |
| [`UnitWithPipGroupNumberOffset`](../manual/content/keys/unitwithpipgroupnumberoffset.md) | `-4,-36` | Where a selected vehicle whose type has pips prints its control group number. | OpenTS |

### [Sidebar]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`HarvesterCounter.ConditionRed`](../manual/content/keys/harvestercounter.conditionred.md) | `50%` | The share of all harvesters that must be at work, or fewer, for the harvester counter to turn red. | Phobos |
| [`HarvesterCounter.ConditionYellow`](../manual/content/keys/harvestercounter.conditionyellow.md) | `99%` | The share of all harvesters that must be at work, or fewer, for the harvester counter to turn yellow. | Phobos |
| [`HarvesterCounter.Force`](../manual/content/keys/harvestercounter.force--ui-controls.md) | `no` | `HarvesterCounter.Force=yes` shows the harvester counter whatever the player's `ShowSidebarCounters` says, and whatever HarvesterCounter.Show says. | OpenYR |
| [`HarvesterCounter.Label`](../manual/content/keys/harvestercounter.label.md) | (none) | The string-table label whose text comes before the numbers of the harvester counter. | Phobos |
| [`HarvesterCounter.Show`](../manual/content/keys/harvestercounter.show.md) | `yes` | Shows the harvester counter to every player with yes, and hides it with no. | Phobos |
| [`PowerDelta.ConditionRed`](../manual/content/keys/powerdelta.conditionred.md) | `100%` | The share of the power made that the power used must exceed for the power counter to turn red. | Phobos |
| [`PowerDelta.ConditionYellow`](../manual/content/keys/powerdelta.conditionyellow.md) | `75%` | The share of the power made that the power used must exceed for the power counter to turn yellow. | Phobos |
| [`PowerDelta.Force`](../manual/content/keys/powerdelta.force--ui-controls.md) | `no` | `PowerDelta.Force=yes` shows the power surplus counter whatever the player's `ShowSidebarCounters` says, and whatever PowerDelta.Show says. | OpenYR |
| [`PowerDelta.Show`](../manual/content/keys/powerdelta.show.md) | `yes` | Shows the power surplus counter to every player with yes, and hides it with no. | Phobos |
| [`SuperWeaponSidebar`](../manual/content/keys/superweaponsidebar.md) | `no` | With yes, the player's superweapon cameos also appear in columns at the left edge of the map area. | Phobos |
| [`SuperWeaponSidebar.CameoHeight`](../manual/content/keys/superweaponsidebar.cameoheight.md) | `48` | The pixels from the top of one superweapon sidebar cameo to the top of the next in its column. | Phobos |
| [`SuperWeaponSidebar.Interval`](../manual/content/keys/superweaponsidebar.interval.md) | `0` | The pixels between one column of the superweapon sidebar and the next. | Phobos |
| [`SuperWeaponSidebar.LeftOffset`](../manual/content/keys/superweaponsidebar.leftoffset.md) | `0` | The pixels from a superweapon sidebar column's left edge to its cameos. | Phobos |
| [`SuperWeaponSidebar.Max`](../manual/content/keys/superweaponsidebar.max.md) | `0` | The most cameos in the first column of the superweapon sidebar; 0 fits as many as the screen height holds. | Phobos |
| [`SuperWeaponSidebar.MaxColumns`](../manual/content/keys/superweaponsidebar.maxcolumns.md) | `0` | The most columns the superweapon sidebar uses; 0 uses as many as fit in a third of the map area. | Phobos |
| [`SuperWeaponSidebar.Pyramid`](../manual/content/keys/superweaponsidebar.pyramid.md) | `yes` | With yes, each column of the superweapon sidebar holds one cameo fewer than the column before it; with no, every column holds as many as the first. | Phobos |
| [`SupportPowersTab`](../manual/content/keys/supportpowerstab--ui-controls.md) | auto, so the player decides | `SupportPowersTab=yes` puts superweapons and support powers on a tab of their own in the modern sidebar for every player, whatever the player's `SupportPowersTab` option says. | OpenYR |

### [UISettings]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`CampaignListSize`](../manual/content/keys/campaignlistsize.md) | The list keeps its own height, which shows about six campaigns | The number of campaigns the campaign list shows without scrolling. | Ares |
| [`ShowBriefingResumeButtonLabel`](../manual/content/keys/showbriefingresumebuttonlabel--ui-controls.md) | `GUI:Resume` | CSF key of the resume button label on the startup briefing. | Phobos |
| [`ShowBriefingResumeButtonStatusLabel`](../manual/content/keys/showbriefingresumebuttonstatuslabel--ui-controls.md) | `STT:BriefingButtonReturn` | CSF key of the resume button's status bar text on the startup briefing. | Phobos |
| [`ShowDebugCampaigns`](../manual/content/keys/showdebugcampaigns.md) | `no` | Also lists the campaigns marked DebugOnly in the campaign list. | Ares |
| [`ShowSummary`](../manual/content/keys/showsummary.md) | `yes` | Whether the campaign list shows a campaign's summary under the difficulty. | Ares |

## Other game files

### Campaign list (`BATTLEMD.INI`)

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Summary`](../manual/content/keys/summary--campaign.md) | `none` | A string table label for the story text the campaign list shows under the difficulty. | Ares |

### Map and scenario files

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`Degrades`](../manual/content/keys/degrades--house-per-scenario.md) | The country's `Degrades` | Whether a side's structures wear down in low power. | Ares |
| [`RepairBaseNodes`](../manual/content/keys/repairbasenodes--house-per-scenario.md) | the [Basic] value | Whether this computer house repairs the structures it builds during a campaign mission, for each difficulty. | Phobos |

### Map and scenario files: [Basic]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`LoadingTheme`](../manual/content/keys/loadingtheme--scenarios.md) | `LOADING` | The theme a campaign mission plays while it loads. | Ares |
| [`RandomMap`](../manual/content/keys/randommap.md) | `no` | Builds the scenario's map with the random map generator instead of reading it from the file. | OpenTS |
| [`UseMPAIBaseNodes`](../manual/content/keys/usempaibasenodes.md) | `no` | Whether the computer houses of a skirmish or multiplayer game follow the base plans the map wrote for their start positions. | OpenYR |

### Map and scenario files: [SpecialFlags]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`ScrapMetal`](../manual/content/keys/scrapmetal.md) | `no` | Whether wrecks leave the scrap animations their types name instead of their ordinary ones. | OpenTS |

### Map packets (`.pkt`)

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`DescriptionText`](../manual/content/keys/descriptiontext--map-packets.md) | The row shows the text that the section's Description gives it | The value is the map's row text in the multiplayer scenario list, shown as written. | OpenYR |

### Music registry (`THEMEMD.INI`)

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`RequiredAddon`](../manual/content/keys/requiredaddon-campaign--themes.md) | `0` | The expansion a campaign belongs to, or the expansion a music track needs. | OpenTS |
| [`Sound`](../manual/content/keys/sound--themes.md) | The track's ID, which is also its section name | `Sound=` names the file the music track plays, without an extension. | OpenTS |
| [`Volume`](../manual/content/keys/volume--themes.md) | `1.0` | The share of full loudness a sound effect or a music track is played at. | OpenTS |

### Music registry (`THEMEMD.INI`): [General]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`CrossFade`](../manual/content/keys/crossfade--themes.md) | `0` | `CrossFade=` in THEMEMD.INI's `[General]` section sets, in seconds, how long a queued music track overlaps the track it replaces. | OpenTS |
| [`FadeOut`](../manual/content/keys/fadeout--themes.md) | `1.5` | `FadeOut=` in THEMEMD.INI's `[General]` section sets how many seconds the current music track takes to fade out when it gives way to a queued track, when the player presses Stop ... | OpenTS |
| [`IonStormVolume`](../manual/content/keys/ionstormvolume--themes.md) | `0.33` | `IonStormVolume=` in THEMEMD.INI's `[General]` section sets how loud the music plays while an ion storm plays its storm sound, as a share of the music's usual level. | OpenTS |

### rmgmd.ini: [General]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`RMGVegetationMapType`](../manual/content/keys/rmgvegetationmaptype.md) | `1` | Which map type entry of the vegetation lists the random map dialog uses, from 0 to 4. | OpenYR |

### Sound registry (`SOUNDMD.INI`): [General]

| Key | Default | Effect | From |
| --- | --- | --- | --- |
| [`DuckEffects`](../manual/content/keys/duckeffects--sounds.md) | auto, so the player decides | `DuckEffects=yes` in `[General]` of a sound file turns every player's sound effects down while EVA, a taunt or a unit's reply speaks, and `no` never does, whatever the player's ... | OpenYR |
| [`SoundMix`](../manual/content/keys/soundmix--sounds.md) | none, so the player decides | `SoundMix=Modern` in `[General]` of a sound file mixes every player's sound the modern way, and `SoundMix=Classic` the way the original engine did, whatever the player's ... | OpenYR |

## SPAWN.INI

Unpatched Yuri's Revenge reads no launch file. A client such as CnCNet writes `SPAWN.INI` beside the game and starts it with `-SPAWN`, and we read the keys below from it. The [launch file page](../manual/content/formats/spawn-ini.md) owns the details, including what makes a launch fail.

Example:

```ini
[Settings]
Scenario=spawnmap.ini
Name=Alice
Side=0
Color=0
AIPlayers=1
Credits=10000
```

| Key | Default | Effect |
| --- | --- | --- |
| [`[Settings] Scenario`](../manual/content/formats/spawn-ini.md#what-the-file-asks-for) | `spawnmap.ini` | The scenario file to play. |
| [`[Settings] IsSinglePlayer`](../manual/content/formats/spawn-ini.md#what-the-file-asks-for) | `no` | `yes` plays a campaign mission instead of a match. |
| [`[Settings] LoadSaveGame`](../manual/content/formats/spawn-ini.md#resuming-a-saved-game) | `no` | `yes` resumes the saved game `SaveGameName` names. |
| [`[Settings] SaveGameName`](../manual/content/formats/spawn-ini.md#resuming-a-saved-game) | (none) | The saved game to resume, written as a file name from the saved-games folder. |
| [`[Settings] Host`](../manual/content/formats/spawn-ini.md#the-host) | `no` | `yes` marks this machine as the host of a game against other machines. |
| [`[Settings] SyncLog`](../manual/content/formats/spawn-ini.md#what-the-file-asks-for) | `no` | `yes` writes the frame check value to the debug log on every frame. |
| [`[Settings] CampaignID`](../manual/content/formats/spawn-ini.md#a-campaign-mission) | `-1` | The campaign a campaign mission belongs to, counted from `0`. `-1` plays it outside any campaign. |
| [`[Settings] DifficultyModeHuman`](../manual/content/formats/spawn-ini.md#a-campaign-mission) | `1` | The difficulty slot, `0` to `2`, of the player's houses in a campaign mission. |
| [`[Settings] DifficultyModeComputer`](../manual/content/formats/spawn-ini.md#a-campaign-mission) | `1` | The difficulty slot, `0` to `2`, of the computer's houses in a campaign mission. |
| [`[Settings] DifficultyName`](../manual/content/formats/spawn-ini.md#what-a-player-is-shown) | (none) | Replaces the difficulty name in the message a campaign mission opens with. |
| [`[Settings] Bases`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `yes` | Whether houses start with a base unit. A match option. |
| [`[Settings] Credits`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `10000` | The credits each house starts with. A match option. |
| [`[Settings] BridgeDestroy`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `yes` | Whether bridges can be destroyed. A match option. |
| [`[Settings] Crates`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | Whether crates appear. A match option. |
| [`[Settings] ShortGame`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | The Short Game option. A match option. |
| [`[Settings] SuperWeapons`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `yes` | `no` withholds the superweapons whose `DisableableFromShell` is `yes`. |
| [`[Settings] GameSpeed`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `0` | The game speed, `0` the fastest to `6` the slowest. |
| [`[Settings] MultiEngineer`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | The Multi Engineer option. A match option. |
| [`[Settings] UnitCount`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `0` | How many starting units each house gets. A match option. |
| [`[Settings] AIPlayers`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `0` | The number of computer players, from `0` to 8 minus the number of people. |
| [`[Settings] AIDifficulty`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `1` | The computer players' difficulty: `0` easy, `1` normal, `2` hard. |
| [`[Settings] AlliesAllowed`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | `no` stops players from changing alliances during play. |
| [`[Settings] GameMode`](../manual/content/formats/spawn-ini.md#the-multiplayer-mode) | `1` | The index of a multiplayer mode in `MPModesMD.ini`; `1` is Battle. |
| [`[Settings] HarvesterTruce`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | The harvester truce option. |
| [`[Settings] FogOfWar`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | The Fog Of War option. A match option. |
| [`[Settings] MCVRedeploy`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `yes` | The Re-Deployable MCV option. A match option. |
| [`[Settings] AutoDeployMCV`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | `yes` deploys every house's starting base unit as the match opens. |
| [`[Settings] TechLevel`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `10` | The tech level of the match. A match option. |
| [`[Settings] Firestorm`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `yes` | `yes` plays the expansion when it is installed. |
| [`[Settings] Seed`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `0` | A nonzero value makes a launch repeatable. In a game against other machines every machine uses it as written. |
| [`[Settings] CoachMode`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | Decides what a defeated player keeps. |
| [`[Settings] AutoSurrender`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `yes` | `yes` destroys the base of a player who leaves; `no` hands it to the computer. |
| [`[Settings] BuildOffAlly`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | `yes` lets a player place buildings next to an ally's buildings whose type allows it. |
| [`[Settings] ComputerAI`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `Classic` | How the computer players think: `Classic`, `Improved` or `Advanced`. |
| [`[Settings] AttackNeutralUnits`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | `yes` lets a target scan consider a neutral house. |
| [`[Settings] ScrapMetal`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | `yes` makes a wreck play its `ScrapExplosion` animations instead of `Explosion`. |
| [`[Settings] PlayMoviesInMultiplayer`](../manual/content/formats/spawn-ini.md#the-options-every-house-plays-under) | `no` | `yes` plays the scenario's movies in a skirmish or a game against other machines. |
| [`[Settings] AutoSaveGame`](../manual/content/formats/spawn-ini.md#automatic-saves) | `0` | The number of frames between automatic saves. `0` or less turns them off. It wins over `AutoSaveInterval`. |
| [`[Settings] AutoSaveInterval`](../manual/content/formats/spawn-ini.md#automatic-saves) | `0` | The number of frames between automatic saves when `AutoSaveGame` is not written. |
| [`[Settings] NextSPAutoSaveId`](../manual/content/formats/spawn-ini.md#automatic-saves) | `1` | The next slot, `1` to `5`, of the campaign's rotating automatic saves. |
| [`[Settings] NextSkirmishAutoSaveId`](../manual/content/formats/spawn-ini.md#automatic-saves) | `1` | The next slot, `1` to `5`, of the skirmish's rotating automatic saves. |
| [`[Settings] Name`](../manual/content/formats/spawn-ini.md#who-is-playing) | (none) | The person's name as UTF-8 text, shortened to 63 bytes. Also read in `[Other1]` to `[Other7]`. |
| [`[Settings] Side`](../manual/content/formats/spawn-ini.md#who-is-playing) | (none) | The person's country, numbered from `0` in the order of the rules' `[Countries]` list. Required. |
| [`[Settings] Color`](../manual/content/formats/spawn-ini.md#who-is-playing) | (none) | The person's player color, `0` to `7`. Required. |
| [`[Settings] IsSpectator`](../manual/content/formats/spawn-ini.md#who-is-playing) | `no` | `yes` makes the person watch instead of play. |
| [`[Other1] Ip`](../manual/content/formats/spawn-ini.md#a-game-against-other-machines) | `0.0.0.0` | The address another person's machine answers on, in `[Other1]` to `[Other7]`. A tunnel makes it unused. |
| [`[Settings] Port`](../manual/content/formats/spawn-ini.md#a-game-against-other-machines) | `1234` | The port this machine listens on, or the tunnel number the tunnel knows it by. `[Other1]` to `[Other7]` hold the other machines' values. |
| [`[Settings] BindAddress`](../manual/content/formats/spawn-ini.md#a-game-against-other-machines) | (none) | The address the listening socket binds. Left out, it binds every address. |
| [`[Tunnel] Ip`](../manual/content/formats/spawn-ini.md#a-game-against-other-machines) | `0.0.0.0` | The address of the tunnel server. |
| [`[Tunnel] Port`](../manual/content/formats/spawn-ini.md#a-game-against-other-machines) | `0` | The port of the tunnel server. A nonzero value plays the match through the tunnel. |
| [`[Settings] ConnTimeout`](../manual/content/formats/spawn-ini.md#a-game-against-other-machines) | `3600` | How long loading may go without progress, in ticks of 16 milliseconds. |
| [`[Settings] ReconnectTimeout`](../manual/content/formats/spawn-ini.md#a-game-against-other-machines) | `2400` | How long a machine may go quiet during play, in ticks of 16 milliseconds. |
| [`[Settings] TimingPolicy`](../manual/content/formats/spawn-ini.md#a-game-against-other-machines) | (none) | `Adaptive` makes this machine's timing master use the adaptive timing table. |
| [`[Settings] SkipScoreScreen`](../manual/content/formats/spawn-ini.md#what-a-player-is-shown) | `no` | `yes` ends a skirmish or network match without its score screen. |
| [`[Settings] CustomLoadScreen`](../manual/content/formats/spawn-ini.md#what-a-player-is-shown) | (none) | The picture shown while the scenario loads. |
| [`[Settings] CustomLoadScreenPos`](../manual/content/formats/spawn-ini.md#what-a-player-is-shown) | (none) | Places the loading bars at `x,y` within the picture. |
| [`[Settings] ComputerAINames`](../manual/content/formats/spawn-ini.md#what-a-player-is-shown) | `no` | Names each computer player after its AI. |
| [`[Settings] DifficultyBasedAINames`](../manual/content/formats/spawn-ini.md#what-a-player-is-shown) | `no` | Names each computer player `Hard AI`, `Medium AI` or `Easy AI`. |
| [`[Settings] QuickMatch`](../manual/content/formats/spawn-ini.md#what-a-player-is-shown) | `no` | Shows every player as `Player 1` to `Player 8` instead of by name. |
| [`[HouseColors] Multi1`](../manual/content/formats/spawn-ini.md#who-is-playing) | `-1` | The color, `0` to `7`, a computer seat plays. `Multi1` to `Multi8` name the seats. `-1` leaves the choice to the game. |
| [`[HouseCountries] Multi1`](../manual/content/formats/spawn-ini.md#who-is-playing) | `-1` | The country a computer seat plays. `Multi1` to `Multi8` name the seats. |
| [`[HouseComputerAI] Multi1`](../manual/content/formats/spawn-ini.md#who-is-playing) | follows `[Settings]` | `Classic`, `Improved` or `Advanced` for a computer seat. `Multi1` to `Multi16` name the seats. Without one the seat follows `[Settings] ComputerAI`. |
| [`[HouseComputerStyle] Multi1`](../manual/content/formats/spawn-ini.md#who-is-playing) | ``Balanced`` | The playing style of an `Advanced` computer seat: `Balanced`, `Rusher`, `Defender`, `Raider` or `Random`. `Multi1` to `Multi16` name the seats. |
| [`[HouseHandicaps] Multi1`](../manual/content/formats/spawn-ini.md#who-is-playing) | `-1` | The difficulty slot a computer seat plays at. `Multi1` to `Multi8` name the seats. `-1` follows `AIDifficulty`. |
| [`[SpawnLocations] Multi1`](../manual/content/formats/spawn-ini.md#who-is-playing) | `-1` | The map start position, `0` to `7`, a seat begins at. `Multi1` to `Multi8` name the seats. |
| [`[IsSpectator] Multi1`](../manual/content/formats/spawn-ini.md#who-is-playing) | `no` | `yes` makes the person in a seat watch instead of play. `Multi1` to `Multi8` name the seats. |
| [`[Multi1_Alliances] HouseAllyOne`](../manual/content/formats/spawn-ini.md#who-is-playing) | `-1` | One seat this seat allies with. `HouseAllyOne` to `HouseAllySixteen` hold up to sixteen, and `[Multi1_Alliances]` to `[Multi8_Alliances]` name the seats. |
| [`[GlobalFlags] GlobalFlag0`](../manual/content/formats/spawn-ini.md#a-campaign-mission) | `no` | A scenario flag a campaign mission starts with set. `GlobalFlag0` to `GlobalFlag49`. |

## OPENTS.INI and the launcher

`OPENTS.INI` describes a deployment: where its files are and which mods and files it starts with. Yuri's Revenge has no such file. The [OPENTS.INI page](../manual/content/formats/opents-ini.md) owns the details, and [the launcher guide](LAUNCHER.md) owns the `[Update]` keys.

Example:

```ini
[Paths]
SearchPaths=INI,MIX,Maps
Mods=HighTech

[Update]
Check=yes
```

| Key | Default | Effect |
| --- | --- | --- |
| [`[Paths] SearchPaths`](../manual/content/formats/opents-ini.md) | `INI,MIX,Maps` | Extra folders the game searches for its files, in the order written. A written list replaces the default. |
| [`[Paths] Mods`](../manual/content/formats/opents-ini.md#the-mods-it-starts-with) | (none) | The mods the game starts with, in the order they are read. A player's own `Mods=` in `RA2MD.INI` replaces it. |
| [`[Paths] DataDirectory`](../manual/content/formats/opents-ini.md#the-data-and-user-directories) | (the game's own directory) | The game data directory, in place of `-DATADIR`. |
| [`[Paths] UserDirectory`](../manual/content/formats/opents-ini.md#the-data-and-user-directories) | (none; the game's own directory) | The user data directory, in place of `-USERDIR`. |
| [`[Saves] CarryScenarioFile`](../manual/content/formats/opents-ini.md#what-a-save-carries) | `no` | `yes` stores a copy of the scenario file in every saved game, and a restart reads that copy. |
| [`[Files] Settings`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `RA2MD.INI` | The file a player's options are read from and saved to. |
| [`[Files] Rules`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `RULESMD.INI` | The rules file. |
| [`[Files] RulesExpansion`](../manual/content/formats/opents-ini.md#the-files-it-reads) | (none) | The expansion's copy of the matching base file, read after it. |
| [`[Files] Art`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `ARTMD.INI` | The artwork definitions. |
| [`[Files] ArtExpansion`](../manual/content/formats/opents-ini.md#the-files-it-reads) | (none) | The expansion's copy of the matching base file, read after it. |
| [`[Files] RA2Art`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `ART.INI` | Red Alert 2's artwork definitions, whose movie list its campaigns' missions index. |
| [`[Files] RA2Rules`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `RULES.INI` | Red Alert 2's rules, whose `[Countries]` order numbers the houses its missions name. |
| [`[Files] RA2Eva`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `EVA.INI` | Red Alert 2's announcer lines, which its missions speak. |
| [`[Files] RA2Audio`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `AUDIO.MIX` | Red Alert 2's sample archive, read for a sample that no Yuri's Revenge archive holds. |
| [`[Files] AI`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `AIMD.INI` | The computer player's data. |
| [`[Files] AIExpansion`](../manual/content/formats/opents-ini.md#the-files-it-reads) | (none) | The expansion's copy of the matching base file, read after it. |
| [`[Files] Sound`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `SOUNDMD.INI` | The sound registry. |
| [`[Files] SoundExpansion`](../manual/content/formats/opents-ini.md#the-files-it-reads) | (none) | The expansion's copy of the matching base file, read after it. |
| [`[Files] Theme`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `THEMEMD.INI` | The music registry. |
| [`[Files] ThemeExpansion`](../manual/content/formats/opents-ini.md#the-files-it-reads) | (none) | The expansion's copy of the matching base file, read after it. |
| [`[Files] Eva`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `EVAMD.INI` | The announcer's lines. |
| [`[Files] Battle`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `BATTLEMD.INI` | The campaign list. |
| [`[Files] BattleExpansion`](../manual/content/formats/opents-ini.md#the-files-it-reads) | (none) | The expansion's copy of the matching base file, read after it. |
| [`[Files] LanguageRules`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `LANGRULE.INI` | The translated rules, read over the other rules. |
| [`[Files] LanguageRulesExpansion`](../manual/content/formats/opents-ini.md#the-files-it-reads) | (none) | The expansion's copy of the matching base file, read after it. |
| [`[Files] MultiplayerRules`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `MPLAYER.INI` | The rules read only outside a campaign. |
| [`[Files] MultiplayerRulesExpansion`](../manual/content/formats/opents-ini.md#the-files-it-reads) | (none) | The expansion's copy of the matching base file, read after it. |
| [`[Files] Tutorial`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `TUTORIAL.INI` | The numbered text lines. |
| [`[Files] UI`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `UIMD.INI` | The interface settings. |
| [`[Files] Mission`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `MISSIONMD.INI` | The campaign mission list, which names each briefing and loading screen. |
| [`[Files] MapSelect`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `MAPSELMD.INI` | The campaign map selection file. |
| [`[Files] TheaterSuffix`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `MD` | The suffix after a theater's root name in the name of its tile set file. |
| [`[Files] Keyboard`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `KEYBOARDMD.INI` | The hotkey file, read at startup and saved by the keyboard dialog. |
| [`[Palettes] Scheme`](../manual/content/formats/opents-ini.md#the-palettes-it-starts-with) | `UNITSNO.PAL` | The palette player colors are built against until a theater loads. |
| [`[Palettes] Game`](../manual/content/formats/opents-ini.md#the-palettes-it-starts-with) | `TEMPERAT.PAL` | The palette the game is drawn with until a theater loads. |
| [`[Archives] ExpandPrefix`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `EXPANDMD` | The prefixes of the numbered expansion archives, separated by commas. |
| [`[Archives] CachePrefix`](../manual/content/formats/opents-ini.md#the-files-it-reads) | `ECACHE` | The prefixes of the numbered cache archives, separated by commas. |
| [`[Archives] Theme`](../manual/content/formats/mod-ini.md) | (none) | A score archive mounted before `THEMEMD.MIX`, so its music is found first. |
| [`[Menu] FollowMenuButtons`](../manual/content/formats/mod-ini.md) | `yes` | `no` keeps every title menu button although the UI file hides, disables or redirects some. |
| [`[Display] OriginalGameFont`](../manual/content/formats/mod-ini.md) | the player's choice | Forces the player's Original game font setting on or off. |
| [`[Display] GlyphFallback`](../manual/content/formats/mod-ini.md) | the player's choice | Forces the player's Glyph fallback setting on or off. |
| [`[Lobby] Sounds`](../manual/content/formats/mod-ini.md) | the player's choice | Forces the sounds of the player's Lobby alerts setting on or off. |
| [`[Lobby] MapFavorites`](../manual/content/formats/mod-ini.md) | `yes` | `no` hides the stars and the Favourites and Recent lists in the map picker. |
| [`[LoadScreen] SideFill`](../manual/content/formats/mod-ini.md) | `yes` | `no` leaves the bars beside the loading picture black in the modern style. |
| [`[LoadScreen] HiResPictures`](../manual/content/formats/mod-ini.md) | `yes` | `no` stops the loading screen looking for high-resolution copies of its picture. |
| [`[LoadScreen] NativeBars`](../manual/content/formats/mod-ini.md) | `yes` | `no` keeps the original title bar, progress strip and player bars in the modern style. |
| [`[LoadScreen] NativeFlags`](../manual/content/formats/mod-ini.md) | `yes` | `no` enlarges the flag pictures with the rest of the loading screen in the modern style. |
| [`[Missions] Progress`](../manual/content/formats/mod-ini.md) | `yes` | `no` hides the count of won missions in the mission list. |
| [`[Missions] RedAlert2`](../manual/content/formats/mod-ini.md) | listed with Yuri's Revenge's own rules and campaign list | `yes` lists the Red Alert 2 missions, `no` leaves them out. |
| [`[Missions] YurisRevenge`](../manual/content/formats/mod-ini.md) | listed with Yuri's Revenge's own rules and campaign list | `yes` lists the Yuri's Revenge missions after the first of each side, `no` leaves them out. |
| [`[Missions] RedAlert2Rules`](../manual/content/formats/mod-ini.md) | yes with Yuri's Revenge's own rules | `yes` gives a Red Alert 2 mission the changes in `ui/ra2rules.ini`, `no` does not. |
| [`[Lobby] Spectators`](../manual/content/formats/mod-ini.md) | the host's choice | `no` stops people joining a LAN game or CnCNet room to watch; `yes` keeps it on. |
| [`[Lobby] Presets`](../manual/content/formats/mod-ini.md) | `yes` | `no` hides the preset bar of the skirmish lobby. |
| [`[Update] FeedURL`](LAUNCHER.md#settings-in-opentsini) | the ten newest GitHub releases | The release feed. An `https://` address, or an absolute local path for tests. A plain `http://` address is refused. |
| [`[Update] Check`](LAUNCHER.md#settings-in-opentsini) | yes | `no`, `0`, `off` or `false` turns update checks off, in the game and in the launcher. The game still starts. |
| [`[Update] AskInLauncher`](LAUNCHER.md#settings-in-opentsini) | no | `yes`, `1`, `on` or `true` makes the launcher check the feed and ask before it starts the game. |
| [`[Update] OfferExperimental`](LAUNCHER.md#settings-in-opentsini) | yes | `no`, `0`, `off` or `false` stops pre-releases from being offered. |
| [`[Update] PatchMaxPercent`](LAUNCHER.md#settings-in-opentsini) | 80 | A patch is used only when its size is at most this percent of the setup's. `0` turns patches off, and the update always downloads the setup. A value that is not a number from 0 to 100 reads as 80. |

## Keeping this page current

Run `python manual/tools/openyr_keys.py` after `python manual/tools/manage.py
update` and commit the result. `--check` exits 1 when the page is stale or a
change record that adds a key has no decision in `openyr_keys.yaml`.
