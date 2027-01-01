---
title: Warhead conditions and effects
summary: "The Phobos keys that decide which objects a warhead acts on, how much it hurts them, and what else it does to them."
category: combat-targeting
keys:
  - Shrapnel.ObeyWarheadTriggerConditions
  - CanC4.AllowZeroDamage
  - ApplyModifiersOnNegativeDamage
  - AffectsAir
  - AffectsGround
  - AffectsUnderground
  - CellSpread.Cylinder
  - AffectsNeutral
  - AffectsVeterancy
  - AffectsAbovePercent
  - AffectsBelowPercent
  - AffectsInvokerOnly
  - AffectsInvokerOnly.Reverse
  - AffectsInvokerOnly.IgnoreInvokerState
  - AllowDamageOnSelf
  - MergeBuildingDamage
  - DamageOwnerMultiplier
  - DamageAlliesMultiplier
  - DamageEnemiesMultiplier
  - DamageSourceHealthMultiplier
  - DamageTargetHealthMultiplier
  - CanKill
  - Rocker.AmplitudeMultiplier
  - Rocker.AmplitudeOverride
  - Nonprovocative
  - CreateGap
  - Reveal
  - ApplyPerTargetEffectsOnDetonate
  - ChangeOwner
  - ChangeOwner.SetAsMindControl
  - ChangeOwner.MindControlAnim
  - BuildingSell
  - BuildingSell.IgnoreUnsellable
  - BuildingUndeploy
  - BuildingUndeploy.Leave
  - Ammo
  - ReverseEngineer
  - ReturnWarhead
  - ReturnWarhead.Damage
  - ReturnWarhead.Chance
  - ReturnWarhead.ApplyChancePerTarget
  - ReturnWarhead.FullDetonation
  - ReturnWarhead.AffectsTarget
  - ReturnWarhead.AffectsHouse
  - PenetratesTransport.Level
  - PenetratesTransport.PassThrough
  - PenetratesTransport.FatalRate
  - PenetratesTransport.DamageMultiplier
  - PenetratesTransport.DamageAll
  - PenetratesTransport.CleanSound
  - Taunt
  - IvanBomb.Detonate
  - IvanBomb.Detonate.SameInvokerOnly
  - IvanBomb.Detonate.PenetratesTransport
  - IvanBomb.Detonate.PenetratesGarrison
  - IvanBomb.Detonate.AffectsParasite
  - IvanBomb.Detonate.AffectTypes
  - PenetratesTransport.PassThroughMultiplier
  - PenetratesTransport.FatalRateMultiplier
  - KillWeapon
  - KillWeapon.AffectsHouse
  - KillWeapon.AffectsTarget
  - KillWeapon.OnFirer
  - KillWeapon.OnFirer.AffectsHouse
  - KillWeapon.OnFirer.AffectsTarget
  - PreventCrewEscape
  - PreventPassengerEscape
  - PreventOccupantEscape
  - NotHuman.DeathSequence
  - SuppressKillWeapons
  - SuppressKillWeapons.Types
  - AnimList.PickRandom
  - AnimList.CreateAll
  - AnimList.CreationInterval
  - AnimList.ScatterMin
  - AnimList.ScatterMax
  - SplashList
  - SplashList.PickRandom
  - SplashList.CreateAll
  - SplashList.CreationInterval
  - SplashList.ScatterMin
  - SplashList.ScatterMax
  - CreateAnimsOnZeroDamage
  - Conventional.IgnoreUnits
  - PlayAnimUnderground
  - PlayAnimAboveSurface
  - AnimZAdjust
  - WarheadAnimZAdjust
  - ShakeIsLocal
  - CombatLightDetailLevel
  - CombatLightDetailLevel.CheckColored
  - CombatLightChance
  - CLIsBlack
  - Debris.Conventional
  - DebrisAnims
  - DebrisTypes.Limit
  - DebrisMinimums
  - MindControl.Anim
  - MindControl.ThreatDelay
  - RemoveParasite
  - RemoveParasite.Allow
  - RemoveParasite.Disallow
  - Parasite.DisableParticleSystem
  - Parasite.ParticleSystem
  - Parasite.CullingTarget
  - Parasite.GrappleAnim
  - Temporal.ApplyVersus
  - Temporal.ApplyMultiplier
  - Psychedelic.StackingMode
  - JumpjetTurnRate
  - JumpjetSpeed
  - JumpjetClimb
  - JumpjetCrash
  - JumpjetHeight
  - JumpjetAccel
  - JumpjetWobbles
  - JumpjetNoWobbles
  - JumpjetDeviation
  - DetonateOnAllMapObjects
  - DetonateOnAllMapObjects.Full
  - DetonateOnAllMapObjects.AffectsTarget
  - DetonateOnAllMapObjects.AffectsHouse
  - DetonateOnAllMapObjects.AffectTypes
  - DetonateOnAllMapObjects.IgnoreTypes
  - DetonateOnAllMapObjects.RequireVerses
  - UnlimboDetonate
  - UnlimboDetonate.ForceLocation
  - UnlimboDetonate.KeepTarget
  - UnlimboDetonate.KeepSelected
related:
  - type: system
    id: warheads
  - type: system
    id: critical-hits
---

These keys come from Phobos and work on any warhead. A warhead that sets none of them works as described under [Warheads](/systems/warheads/).

## Which objects a warhead acts on

[`AffectsAir`](/keys/affectsair/) and [`AffectsGround`](/keys/affectsground/) turn off the damage to objects in the air or on the ground, and [`AffectsUnderground`](/keys/affectsunderground/) adds vehicles that are digging. With [`CellSpread.Cylinder`](/keys/cellspread.cylinder/) the height of an object no longer counts as distance.

A target must also meet the other conditions. They test its owner ([`AffectsNeutral`](/keys/affectsneutral/)), its rank ([`AffectsVeterancy`](/keys/affectsveterancy/)) and the strength it has left ([`AffectsAbovePercent`](/keys/affectsabovepercent/), [`AffectsBelowPercent`](/keys/affectsbelowpercent/)). [`AffectsInvokerOnly`](/keys/affectsinvokeronly/) limits the warhead to the object that fired it. The firer takes area damage only with `DamageSelf` or [`AllowDamageOnSelf`](/keys/allowdamageonself/).

A target that fails a condition takes no damage at all, and no other effect of the warhead reaches it.

## Damage

The damage is multiplied for targets of the firer's own house, of its allies and of its enemies. Each of the three multipliers has a version in `[CombatDamage]` for every warhead, one for firers that are berzerk, and one for warheads with `AffectsEnemies=no`. [`DamageSourceHealthMultiplier`](/keys/damagesourcehealthmultiplier/) and [`DamageTargetHealthMultiplier`](/keys/damagetargethealthmultiplier/) add to the multiplier by the strength the firer and the target have left. A hit that does damage never drops below 1 point.

A blast hurts a structure once for each of its cells in reach. [`MergeBuildingDamage`](/keys/mergebuildingdamage/) adds these hits up into one. [`CanKill`](/keys/cankill/)`=no` leaves every target at least 1 point of strength.

A target does not fire back at a [`Nonprovocative`](/keys/nonprovocative/) warhead, and its owner gets no warning.

## What else a warhead does

Most effects reach the objects the warhead acts on when its projectile bursts, or with the damage when [`ApplyPerTargetEffectsOnDetonate`](/keys/applypertargeteffectsondetonate/)`=no`.

- [`ChangeOwner`](/keys/changeowner/) hands the targets to the firer's house, for good or as mind control.
- `Convert0.From` and `Convert0.To` turn targets of one type into another. `Convert0.AffectsHouse` limits the pair to some owners, and `Convert1` and so on add more pairs.
- [`BuildingSell`](/keys/buildingsell/) and [`BuildingUndeploy`](/keys/buildingundeploy/) sell structures or turn them back into vehicles.
- [`Ammo`](/keys/ammo/) gives or takes ammunition, [`ReverseEngineer`](/keys/reverseengineer/) teaches the firer's house the type, and [`Taunt`](/keys/taunt/) makes the target attack the firer.
- [`ReturnWarhead`](/keys/returnwarhead/) strikes the firer from each target.
- [`IvanBomb.Detonate`](/keys/ivanbomb.detonate/) sets off Ivan bombs on the targets.
- [`PenetratesTransport.Level`](/keys/penetratestransport.level/) lets the damage reach the passengers of a transport. The warhead's level must be as high as that of the transport and of the passenger.

Where the projectile bursts, `SpawnsCrate0.Type` and `SpawnsCrate0.Weight` leave a crate, picked by weight from all entries. `SpawnsCrate.Type` is the first entry too. [`Reveal`](/keys/reveal/) reveals the map to the firer's house, and [`CreateGap`](/keys/creategap/) covers it for the others.

## What a warhead destroys

[`KillWeapon`](/keys/killweapon/) goes off on each object the warhead destroys, and [`KillWeapon.OnFirer`](/keys/killweapon.onfirer/) on the firer. Object types with [`SuppressKillWeapons`](/keys/suppresskillweapons/)`=yes` set off neither.

[`PreventCrewEscape`](/keys/preventcrewescape/), [`PreventPassengerEscape`](/keys/preventpassengerescape/) and [`PreventOccupantEscape`](/keys/preventoccupantescape/) keep crews, passengers and garrisons from getting out. [`NotHuman.DeathSequence`](/keys/nothuman.deathsequence/) picks the death sequence of soldiers with `NotHuman=yes`.

## What a blast looks like

The damage picks the animation from `AnimList`, or from `SplashList` for a `Conventional=yes` warhead over water. Both lists take the same settings: `PickRandom` picks at random, `CreateAll` plays every entry, `CreationInterval` leaves bursts without an animation, and `ScatterMin` and `ScatterMax` move the animation away from the burst. A warhead can have its own [`SplashList`](/keys/splashlist/).

[`PlayAnimUnderground`](/keys/playanimunderground/) and [`PlayAnimAboveSurface`](/keys/playanimabovesurface/) decide what a burst under the ground shows. [`CombatLightChance`](/keys/combatlightchance/) and [`CombatLightDetailLevel`](/keys/combatlightdetaillevel/) limit the flash, [`CLIsBlack`](/keys/clisblack/) turns it dark, and [`ShakeIsLocal`](/keys/shakeislocal/) keeps the shake to bursts on the screen.

[`DebrisMinimums`](/keys/debrisminimums/) and [`DebrisTypes.Limit`](/keys/debristypes.limit/) share the debris out over its types, for warheads and for objects that are destroyed.

## Warheads that take hold

- Mind control has its own ring with [`MindControl.Anim`](/keys/mindcontrol.anim/), and [`MindControl.ThreatDelay`](/keys/mindcontrol.threatdelay/) keeps units from attacking a new captive at once.
- A parasite can kill other kinds of victim at its first bite with [`Parasite.CullingTarget`](/keys/parasite.cullingtarget/) and change its sparks. [`RemoveParasite`](/keys/removeparasite/) removes parasites from the target.
- [`Temporal.ApplyVersus`](/keys/temporal.applyversus/) and [`Temporal.ApplyMultiplier`](/keys/temporal.applymultiplier/) make armor and bonuses count for the speed of a warp.
- [`Psychedelic.StackingMode`](/keys/psychedelic.stackingmode/) decides how the times of several hits add up.
- A warhead with `IsLocomotor=yes` can set the `Jumpjet` keys for the vehicles it lifts.

## Shots that strike everywhere or carry their firer

With [`DetonateOnAllMapObjects`](/keys/detonateonallmapobjects/) the shot bursts on every object that its lists of kinds, owners and types name, and not at its target.

The firer of a weapon with `LimboLaunch=yes` leaves the map with its shot. [`UnlimboDetonate`](/keys/unlimbodetonate/) puts it down where the shot bursts. If there is no place for it, it is destroyed.

## Healing, weak hits and shrapnel

`ApplyModifiersOnNegativeDamage=yes` makes `Verses` and `PercentAtMax` count for a warhead that heals. A structure with `CanC4=no` loses at least one point to every hit, unless it has `CanC4.AllowZeroDamage=yes`. With `Shrapnel.ObeyWarheadTriggerConditions=yes` a projectile throws shrapnel only when its warhead may act on the target.
