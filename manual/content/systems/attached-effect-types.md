---
title: Attached effect types
summary: "Phobos AttachEffectTypes: named effects that object types, weapons and warheads put on objects, changing their firepower, armor, speed, reload, range, cloaking and critical hits, reflecting damage and setting off weapons until they expire or are discarded."
category: combat-targeting
keys:
  - AttachEffect.AttachTypes
  - Tint.Color
  - Tint.Intensity
  - Tint.VisibleToHouses
  - Tint.Cumulative
  - CumulativeAnimations
  - CumulativeAnimations.RestartOnChange
  - CumulativeAnimations.CountIncrement
  - Animation.HideIfAttachedWith
  - AllowTransfer
  - AllowTransfer.Convert
  - OpenTopped.UseTransportRangeModifiers
  - OpenTopped.CheckTransportDisableWeapons
  - AttachEffect.DurationOverrides
  - AttachEffect.Delays
  - AttachEffect.InitialDelays
  - AttachEffect.RecreationDelays
  - AttachEffect.AttachOnOwnerChange
  - AttachEffects.AttachOnOwnerChange
  - AttachEffect.CumulativeSourceMaxCount
  - AttachEffect.CumulativeRefreshAll
  - AttachEffect.CumulativeRefreshAll.OnAttach
  - AttachEffect.CumulativeRefreshSameSourceOnly
  - AttachEffect.ReplaceLongerDuration
  - AttachEffect.RemoveTypes
  - AttachEffect.RemoveGroups
  - AttachEffect.CumulativeRemoveMinCounts
  - AttachEffect.CumulativeRemoveMaxCounts
  - AttachEffect.RequiredTypes
  - AttachEffect.RequiredGroups
  - AttachEffect.RequiredMinCounts
  - AttachEffect.RequiredMaxCounts
  - AttachEffect.Required.Any
  - AttachEffect.Required.Houses
  - AttachEffect.DisallowedTypes
  - AttachEffect.DisallowedGroups
  - AttachEffect.DisallowedMinCounts
  - AttachEffect.DisallowedMaxCounts
  - AttachEffect.Disallowed.Any
  - AttachEffect.Disallowed.Houses
  - AttachEffect.CheckOnFirer
  - AttachEffect.IgnoreFromSameSource
  - AttachEffect.SameSourceOnly
  - Duration
  - Duration.ApplyFirepowerMult
  - Duration.ApplyArmorMultOnTarget
  - Cumulative
  - Cumulative.MaxCount
  - Powered
  - DiscardOn
  - DiscardOn.Ammo.MinimumAmount
  - DiscardOn.Ammo.MaximumAmount
  - DiscardOn.Health.AbovePercent
  - DiscardOn.Health.BelowPercent
  - DiscardOn.Firing.Count
  - DiscardOn.ReceivedDamage.Count
  - DiscardOn.ReceivedDamage.AffectsHouse
  - DiscardOn.OwnerChange.HumanToComputer
  - DiscardOn.OwnerChange.ComputerToHuman
  - DiscardOn.Missions
  - DiscardOn.AIMissions
  - DiscardOn.LandTypes
  - DiscardOn.Sequences
  - DiscardOn.Sequences.Immediate
  - DiscardOn.RangeOverride
  - DiscardOn.MoveBasedOnDestination
  - DiscardOn.ConsiderHarvestingAsStationary
  - PenetratesIronCurtain
  - PenetratesForceShield
  - AffectTypes
  - IgnoreTypes
  - AffectsTarget
  - Animation
  - Animation.ResetOnReapply
  - Animation.OfflineAction
  - Animation.TemporalAction
  - Animation.UseInvokerAsOwner
  - ExpireWeapon
  - ExpireWeapon.TriggerOn
  - ExpireWeapon.CumulativeOnlyOnce
  - ExpireWeapon.UseInvokerAsOwner
  - FirepowerMultiplier
  - ArmorMultiplier
  - ArmorMultiplier.AllowWarheads
  - ArmorMultiplier.DisallowWarheads
  - ArmorMultiplier.Chance
  - ArmorMultiplier.Delay
  - ArmorMultiplier.AffectsHouse
  - ArmorMultiplier.HitAnim
  - SpeedMultiplier
  - ROFMultiplier
  - ROFMultiplier.ApplyOnCurrentTimer
  - Cloakable
  - ForceDecloak
  - WeaponRange.Multiplier
  - WeaponRange.ExtraRange
  - WeaponRange.AllowWeapons
  - WeaponRange.DisallowWeapons
  - Crit.Multiplier
  - Crit.ExtraChance
  - Crit.AllowWarheads
  - Crit.DisallowWarheads
  - DisableWeapons
  - Unkillable
  - RevengeWeapon
  - RevengeWeapon.AffectsHouse
  - RevengeWeapon.AffectsHouses
  - RevengeWeapon.UseInvokerAsOwner
  - SuppressRevengeWeapons
  - SuppressRevengeWeapons.Types
  - ReflectDamage
  - ReflectDamage.Warhead
  - ReflectDamage.Warhead.Detonate
  - ReflectDamage.Multiplier
  - ReflectDamage.Override
  - ReflectDamage.AffectsHouse
  - ReflectDamage.AffectsHouses
  - ReflectDamage.Chance
  - ReflectDamage.Delay
  - ReflectDamage.UseInvokerAsOwner
  - SuppressReflectDamage
  - SuppressReflectDamage.Types
  - SuppressReflectDamage.Groups
  - LaserTrail.Type
  - Groups
related:
  - type: system
    id: attach-effects
  - type: system
    id: critical-hits
  - type: system
    id: cloaking
---

An attached effect type is a named section of Phobos keys that describes a timed effect. An object type or a country gives its objects effects of their own, a weapon puts them on the object it is fired at, and a warhead puts them on each object its projectile bursts on. While an effect works, it changes the object's firepower, armor, speed, reload, weapon range, cloaking or critical hit chance, can stop it firing or dying, can deal damage back to attackers or strike the object that destroys it, and can show an animation. Weapons can also require or forbid effects on their target before they fire. The keys follow the Phobos documentation's [attached effects](https://phobos.readthedocs.io/en/latest/New-or-Enhanced-Logics.html#attached-effects) section; this page describes what this engine does with them. Rules without these keys play as before.

These effects are separate from the Ares effects on [Attached effects](/systems/attach-effects/). An object can have both, and their multipliers multiply together.

```ini title="rulesmd.ini"
[AttachEffectTypes]
0=Overcharged

[Overcharged] ; example attached effect type
Duration=300
FirepowerMultiplier=1.5
ROFMultiplier=0.75
Animation=TWLT026
DiscardOn=entry

[MyBoostWH] ; example Warhead
AttachEffect.AttachTypes=Overcharged
```

## Defining a type

The `[AttachEffectTypes]` list names the types, and each type reads the keys of the section with its name. A name that an `AttachEffect.AttachTypes` or `AttachEffect.RemoveTypes` key uses without the list naming it also becomes a type. A type whose section is missing keeps every default, which gives it a [`Duration`](/keys/duration/#scope-attacheffecttype) of 0.

[`Groups`](/keys/groups/) puts a type in one or more named groups, which `AttachEffect.RemoveGroups` can remove together and the group keys of weapon requirements and `SuppressReflectDamage` test. Group names are free text.

## Where effects come from

- **An object type.** [`AttachEffect.AttachTypes`](/keys/attacheffect.attachtypes/#scope-aircrafttype) on a vehicle, infantry, aircraft or structure type lists the effects every object of the type keeps on itself. They are attached on the object's first frame in play. [`AttachEffect.Delays`](/keys/attacheffect.delays/), [`AttachEffect.InitialDelays`](/keys/attacheffect.initialdelays/), [`AttachEffect.RecreationDelays`](/keys/attacheffect.recreationdelays/) and [`AttachEffect.DurationOverrides`](/keys/attacheffect.durationoverrides/#scope-aircrafttype) give each listed effect its own value, in list order; an effect past the end of a list takes the list's last value.
- **A country.** [`AttachEffect.AttachTypes`](/keys/attacheffect.attachtypes/#scope-housetype) on a country lists effects every object of a house of that country gets on its first frame in play, with the country's own [`AttachEffect.Delays`](/keys/attacheffect.delays/#scope-housetype), [`AttachEffect.InitialDelays`](/keys/attacheffect.initialdelays/#scope-housetype), [`AttachEffect.RecreationDelays`](/keys/attacheffect.recreationdelays/#scope-housetype) and [`AttachEffect.DurationOverrides`](/keys/attacheffect.durationoverrides/#scope-housetype). They work as an object type's own effects do. An object that a house takes over gets the new country's effects only with [`AttachEffect.AttachOnOwnerChange=yes`](/keys/attacheffect.attachonownerchange/), whose default is [`[General]` `AttachEffects.AttachOnOwnerChange`](/keys/attacheffects.attachonownerchange/). A country based on another with `ParentCountry` does not take these keys from it.
- **A weapon.** [`AttachEffect.AttachTypes`](/keys/attacheffect.attachtypes/#scope-weapontype) on a weapon attaches the effects to the object the weapon is fired at, each time it fires. This includes weapons that fire no projectile, such as spawners. A shot at the ground attaches nothing.
- **A warhead.** [`AttachEffect.AttachTypes`](/keys/attacheffect.attachtypes/#scope-warheadtype) on a warhead attaches the effects to each object its projectile bursts on, before the burst's damage and its [critical hits](/systems/critical-hits/). Without `CellSpread` only the object the projectile was fired at, within 64 leptons of the burst, is reached; with `CellSpread`, every object within that many cells. An object is left out when it is inside a transport or building, destroyed or being warped out, when the warhead's `AffectsAllies`, `AffectsOwner` or `AffectsEnemies` spares its owner, or when `EffectsRequireVerses=yes`, the default, and the warhead's `Verses` against its armor are 0%.

The object that fired the weapon or projectile is the effect's invoker, and the weapon's or projectile's warhead is its source. An object type's or country's effect has the object itself as invoker and source.

## Attaching

An effect is attached to an object under the Iron Curtain only when the type has [`PenetratesIronCurtain=yes`](/keys/penetratesironcurtain/). For a force-shielded object [`PenetratesForceShield`](/keys/penetratesforceshield/) decides instead, and it defaults to `PenetratesIronCurtain`. [`AffectsTarget`](/keys/affectstarget/) limits the kinds of object it can go on, with aircraft judged as `aircraft`, and [`AffectTypes`](/keys/affecttypes/) and [`IgnoreTypes`](/keys/ignoretypes/) limit their types.

An object holds one instance of a type that is not [`Cumulative`](/keys/cumulative/). Attaching the type again restarts that instance when the new duration is at least the time it has left, which always holds for an instance without end, or always with [`AttachEffect.ReplaceLongerDuration=yes`](/keys/attacheffect.replacelongerduration/#scope-warheadtype). Otherwise only its animation restarts, with [`Animation.ResetOnReapply=yes`](/keys/animation.resetonreapply/).

Each attach of a `Cumulative=yes` type adds another instance, until the object holds [`Cumulative.MaxCount`](/keys/cumulative.maxcount/) instances of the type, or [`AttachEffect.CumulativeSourceMaxCount`](/keys/attacheffect.cumulativesourcemaxcount/) from the same invoker and source. At either limit no instance is added: the matching instance with the least time left restarts by the rule above, or with [`AttachEffect.CumulativeRefreshAll=yes`](/keys/attacheffect.cumulativerefreshall/#scope-warheadtype) every matching instance restarts. [`AttachEffect.CumulativeRefreshSameSourceOnly`](/keys/attacheffect.cumulativerefreshsamesourceonly/#scope-warheadtype), on by default, limits the matching instances to those from the same invoker and source. With [`AttachEffect.CumulativeRefreshAll.OnAttach=yes`](/keys/attacheffect.cumulativerefreshall.onattach/#scope-warheadtype) as well, the matching instances also restart when an attach below the limit adds one.

## Duration

[`Duration`](/keys/duration/#scope-attacheffecttype) is the effect's time in frames, and a negative value lasts until the effect is removed. An `AttachEffect.DurationOverrides` value other than 0 replaces it for that source. An instance's duration is worked out when it is attached and each time it restarts:

- with [`Duration.ApplyFirepowerMult=yes`](/keys/duration.applyfirepowermult/), it is multiplied by the invoker's firepower multiplier: its house's, its own, its attached effects' and its veteran firepower. An effect whose invoker is gone keeps the plain duration;
- with [`Duration.ApplyArmorMultOnTarget=yes`](/keys/duration.applyarmormultontarget/), it is then divided by the object's armor multiplier: its house's for its kind, its `ArmorBias`, its attached effects' and its veteran armor. On attach, the new effect's own `ArmorMultiplier` counts too; a [limited](#limited-armor-multipliers) one counts when its chance roll and `ArmorMultiplier.AffectsHouse`, judged from the object's owner toward the invoker's house, pass, and then starts its delay.

Each step drops the fraction and never goes below 0. A duration of 0 or below skips both steps, and an armor multiplier of 0 or below skips the second.

An effect counts down one frame on each of the object's frames. It does not count down while the object is inside a transport or building, or while a temporal weapon is warping it out.

A weapon's or warhead's effect ends when its duration runs out. An object type's own effect waits [`AttachEffect.Delays`](/keys/attacheffect.delays/) frames instead, doing nothing, and then starts again; the default of 0 restarts it at once, and -1 ends it for good. Its [`AttachEffect.InitialDelays`](/keys/attacheffect.initialdelays/) value holds it back for that many frames before it first works.

A [`Powered=yes`](/keys/powered/#scope-attacheffecttype) effect does nothing while its object is shut down or stunned by an EMP, or is a structure without power. Its duration still counts down.

## What an effect does

The multipliers of every working effect on the object multiply together and with the Ares effects:

- [`FirepowerMultiplier`](/keys/firepowermultiplier/) multiplies the damage of the object's weapons;
- [`ArmorMultiplier`](/keys/armormultiplier/) divides the damage the object takes; a product of 0 or below means the object takes no damage from unforced hits;
- [`SpeedMultiplier`](/keys/speedmultiplier/) multiplies a moving object's speed;
- [`ROFMultiplier`](/keys/rofmultiplier/) multiplies the time the object takes to reload. With [`ROFMultiplier.ApplyOnCurrentTimer`](/keys/rofmultiplier.applyoncurrenttimer/), on by default, a reload in progress is multiplied too when the effect starts working, if the multiplier is above 0.

[`Cloakable=yes`](/keys/cloakable/#scope-attacheffecttype) lets the object cloak itself. [`ForceDecloak=yes`](/keys/forcedecloak/) uncloaks a cloaked object when the effect starts working and keeps it from cloaking while the effect works.

[`WeaponRange.Multiplier`](/keys/weaponrange.multiplier/) and [`WeaponRange.ExtraRange`](/keys/weaponrange.extrarange/) change the range of the object's weapons. The multipliers of the working effects that [`WeaponRange.AllowWeapons`](/keys/weaponrange.allowweapons/) and [`WeaponRange.DisallowWeapons`](/keys/weaponrange.disallowweapons/) let apply to the weapon multiply the range in turn, each dropping the fraction and a negative one counting as 0. The sum of their `ExtraRange` values, in cells, is then added, and the range never goes below 0. For an open-topped transport whose passengers limit its range, the limited range is changed. A weapon with a range of -2 cells keeps it.

[`Crit.Multiplier`](/keys/crit.multiplier/) and [`Crit.ExtraChance`](/keys/crit.extrachance/) change the chance of the object's warheads to deal [critical hits](/systems/critical-hits/#the-chance).

[`DisableWeapons=yes`](/keys/disableweapons/) keeps the object from firing, as reloading does, so it keeps its target. [`Unkillable=yes`](/keys/unkillable/) leaves an object that a hit would destroy with 1 point of strength, and the hit deals nothing.

### Reflected damage

An effect with [`ReflectDamage=yes`](/keys/reflectdamage/) deals damage the object takes back to the object that dealt it. Each damaging hit from an object is tested once for each working effect with the key, using the damage left after the object's armor and multipliers, also on the hit that destroys it. Healing and hits with no attacking object are not reflected. For each effect the hit:

1. is skipped while the effect's [`ReflectDamage.Delay`](/keys/reflectdamage.delay/) from an earlier reflection runs;
2. rolls the effect's [`ReflectDamage.Chance`](/keys/reflectdamage.chance/), with the game's synchronised random numbers, when the chance is below 1;
3. is skipped when the hit's warhead has [`SuppressReflectDamage=yes`](/keys/suppressreflectdamage/), for every effect when neither [`SuppressReflectDamage.Types`](/keys/suppressreflectdamage.types/) nor [`SuppressReflectDamage.Groups`](/keys/suppressreflectdamage.groups/) is set, and otherwise for the effects of the listed types or in the listed groups;
4. checks [`ReflectDamage.AffectsHouse`](/keys/reflectdamage.affectshouse/), judged from the house the reflected damage comes from toward the attacking house;
5. deals [`ReflectDamage.Override`](/keys/reflectdamage.override/), or the damage times [`ReflectDamage.Multiplier`](/keys/reflectdamage.multiplier/) with the fraction dropped, with [`ReflectDamage.Warhead`](/keys/reflectdamage.warhead/) or the rules' `C4Warhead`, and starts the delay.

The damage comes from the object and its owner, or with [`ReflectDamage.UseInvokerAsOwner=yes`](/keys/reflectdamage.useinvokerasowner/) from the invoker. When the invoker is gone or `AffectsHouse` refuses its owner, the damage comes from the invoker's house without a firer, if `AffectsHouse` allows that house. With [`ReflectDamage.Warhead.Detonate=yes`](/keys/reflectdamage.warhead.detonate/) the warhead bursts at the attacker, as a burst of the rules' `Invisible` projectile; otherwise the attacker takes the damage directly. A hit by a warhead that is being dealt as reflected damage is not reflected again, so two objects never reflect the same hit back and forth.

### Revenge weapons

When an object is destroyed by another object that is still in the game, the [`RevengeWeapon`](/keys/revengeweapon/#scope-aircrafttype) of its type and the [`RevengeWeapon`](/keys/revengeweapon/#scope-attacheffecttype) of each of its working effects go off at the destroyer's centre, aimed at it, with each weapon's own `Damage`. They go off after the object's death weapon. A type's weapon belongs to the destroyed object and its owner. An effect's belongs to the object and its owner too, or with [`RevengeWeapon.UseInvokerAsOwner=yes`](/keys/revengeweapon.useinvokerasowner/) to the invoker, or to the invoker's house without a firer when the invoker is gone or `AffectsHouse` refuses its owner.

Each weapon goes off only when its [`RevengeWeapon.AffectsHouse`](/keys/revengeweapon.affectshouse/#scope-aircrafttype) allows the destroyer's owner, judged from the house the weapon belongs to. A destroying warhead with [`SuppressRevengeWeapons=yes`](/keys/suppressrevengeweapons/) stops every revenge weapon, or only those in [`SuppressRevengeWeapons.Types`](/keys/suppressrevengeweapons.types/) when it lists any.

## Weapon requirements

A weapon can require effects on its target before it fires. [`AttachEffect.RequiredTypes`](/keys/attacheffect.requiredtypes/) and [`AttachEffect.RequiredGroups`](/keys/attacheffect.requiredgroups/) name effects the target must have, and [`AttachEffect.DisallowedTypes`](/keys/attacheffect.disallowedtypes/) and [`AttachEffect.DisallowedGroups`](/keys/attacheffect.disallowedgroups/) effects it must not have. With [`AttachEffect.CheckOnFirer=yes`](/keys/attacheffect.checkonfirer/) the firer is tested instead. Without it, a shot at the ground or at anything that is not a vehicle, infantryman, aircraft or structure passes.

The weapon fails when the tested object has a disallowed type working, any one of them by default or all of them with [`AttachEffect.Disallowed.Any=no`](/keys/attacheffect.disallowed.any/). It also fails when the object lacks a required type, all of them being needed by default or one with [`AttachEffect.Required.Any=yes`](/keys/attacheffect.required.any/). Each of the four keys is tested on its own; a group key tests every type in its groups, in the order the types are defined. Only working instances count:

- a cumulative type counts when its number of instances is within its entries of [`AttachEffect.RequiredMinCounts`](/keys/attacheffect.requiredmincounts/) and [`AttachEffect.RequiredMaxCounts`](/keys/attacheffect.requiredmaxcounts/), or [`AttachEffect.DisallowedMinCounts`](/keys/attacheffect.disallowedmincounts/) and [`AttachEffect.DisallowedMaxCounts`](/keys/attacheffect.disallowedmaxcounts/);
- [`AttachEffect.Required.Houses`](/keys/attacheffect.required.houses/) and [`AttachEffect.Disallowed.Houses`](/keys/attacheffect.disallowed.houses/) leave out instances whose invoker's house they refuse, judged from the firer's owner;
- [`AttachEffect.IgnoreFromSameSource=yes`](/keys/attacheffect.ignorefromsamesource/) leaves out instances this firer attached with this weapon's warhead, and [`AttachEffect.SameSourceOnly=yes`](/keys/attacheffect.samesourceonly/) leaves out every other one.

The tests run where `CanTarget` and `CanTargetHouses` do: when an object picks between its two weapons, where a weapon that fails leaves the target to the other; when it looks for targets on its own; before each shot, where a failing weapon does not fire; and for the objects a projectile's `ShrapnelWeapon` picks, with the projectile's firer as the firer. They do not limit the cell an `AreaFire` weapon strikes.

### Limited armor multipliers

An `ArmorMultiplier` other than 1 with any of [`ArmorMultiplier.AllowWarheads`](/keys/armormultiplier.allowwarheads/), [`ArmorMultiplier.DisallowWarheads`](/keys/armormultiplier.disallowwarheads/), a [`ArmorMultiplier.Chance`](/keys/armormultiplier.chance/) below 1, an [`ArmorMultiplier.Delay`](/keys/armormultiplier.delay/) or an [`ArmorMultiplier.AffectsHouse`](/keys/armormultiplier.affectshouse/) other than `all`, or any [`ArmorMultiplier.HitAnim`](/keys/armormultiplier.hitanim/), is judged hit by hit. It applies only to a damaging hit that lands, not to the damage estimates objects use to pick targets or to a shield's `ApplyArmorMult`. For each hit it:

1. skips the hit while its delay from an earlier hit runs;
2. rolls its chance, with the game's synchronised random numbers, when the chance is below 1;
3. checks `ArmorMultiplier.AffectsHouse`, judged from the attacking house toward the object's owner;
4. checks the warhead against the two lists;
5. multiplies the damage divisor, starts its delay and plays one `HitAnim` entry, picked at random, at the object.

### Animation

[`LaserTrail.Type`](/keys/lasertrail.type/) draws a [laser trail](/systems/laser-trails/) from the object's centre for as long as the object holds the effect, working or not.

[`Animation`](/keys/animation/) loops on the object while the effect works and the object is on the map and not cloaked. With [`Animation.OfflineAction=Hides`](/keys/animation.offlineaction/), the default, it is removed while a `Powered` effect does nothing, and with [`Animation.TemporalAction=Hides`](/keys/animation.temporalaction/) while a temporal weapon warps the object out. Their other values act on the animation while that state lasts: `Paused` stops it, `Temporal` draws it as an object held by a temporal weapon is drawn, `PausedTemporal` does both, and `None` leaves it playing. The animation belongs to the object's owner, or with [`Animation.UseInvokerAsOwner=yes`](/keys/animation.useinvokerasowner/) to the invoker's house.

[`Animation.HideIfAttachedWith`](/keys/animation.hideifattachedwith/) removes the animation while the object has an active instance of any type it lists.

`Animation.DrawOffset0`, `Animation.DrawOffset1` and so on each give a pixel offset, `X,Y`, from where the animation would be drawn. Reading stops at the first number that is missing or is `0,0`. The first offset whose `Animation.DrawOffset<n>.RequiredTypes` are all active on the object applies, and an offset with no required types always does; with none, the animation is drawn in place. The offset is tested every frame the effect works.

[`CumulativeAnimations`](/keys/cumulativeanimations/) replaces `Animation` for a type with `Cumulative=yes`. One animation shows for all the type's active instances, held by the instance with the most time left, an endless one outlasting the rest. It follows the number of active instances: the first entry for one, the second for two, and the last for any more, or at every [`CumulativeAnimations.CountIncrement`](/keys/cumulativeanimations.countincrement/) instances when that is above 1. When the holder ends, the animation passes to the instance that now lasts longest. A new animation starts from its first frame, or with [`CumulativeAnimations.RestartOnChange=no`](/keys/cumulativeanimations.restartonchange/) from the same share of its length as the one it replaces.

### Tint

An active effect with [`Tint.Color`](/keys/tint.color/#scope-attacheffecttype) adds that colour to the object's drawing, and [`Tint.Intensity`](/keys/tint.intensity/#scope-attacheffecttype) adds to its brightness. The local player sees the tint when its relation to the object's owner is in [`Tint.VisibleToHouses`](/keys/tint.visibletohouses/#scope-attacheffecttype). Every active instance of a cumulative type adds its tint, or the type adds it once with [`Tint.Cumulative=no`](/keys/tint.cumulative/). The tints of all the object's effects and its shield combine: the colours bit by bit, the intensities by adding them. The tint changes only the picture.

## Ending

An effect ends for one of four reasons. It fires its [`ExpireWeapon`](/keys/expireweapon/) when [`ExpireWeapon.TriggerOn`](/keys/expireweapon.triggeron/) names that reason: `expire`, `discard`, `remove` or `death`, or `all`.

- **Expire.** A weapon's or warhead's effect runs out of time, or an object type's own effect with an `AttachEffect.Delays` of -1 does.
- **Discard.** A [`DiscardOn`](/keys/discardon/) condition holds while the effect runs, with or without power. Except for `entry`, the effect ends on the object's next frame.
- **Remove.** A weapon fired at the object, or a warhead that reaches it, lists the type in [`AttachEffect.RemoveTypes`](/keys/attacheffect.removetypes/#scope-warheadtype) or one of its groups in [`AttachEffect.RemoveGroups`](/keys/attacheffect.removegroups/#scope-warheadtype). This happens after the same weapon or warhead attaches its own effects.
- **Death.** The object is destroyed. Every effect with the `death` trigger fires its weapon.

An object type's own effect with an [`AttachEffect.RecreationDelays`](/keys/attacheffect.recreationdelays/) value of 0 or more does not end when it is discarded or removed. It does nothing for that many frames and then starts again.

### Discard conditions

`DiscardOn` takes a comma-separated list of these conditions:

| Condition | The effect is discarded when |
| --- | --- |
| `entry` | the object leaves the map, such as by entering a transport or building; this ends the effect even while it waits on a delay |
| `move` | a vehicle, infantryman or aircraft is moving, or with [`DiscardOn.MoveBasedOnDestination=yes`](/keys/discardon.movebasedondestination/#scope-attacheffecttype) has a destination |
| `stationary` | a vehicle, infantryman or aircraft is not moving; harvesting counts as not moving unless [`DiscardOn.ConsiderHarvestingAsStationary=no`](/keys/discardon.considerharvestingasstationary/#scope-attacheffecttype) |
| `harvesting` | with `DiscardOn.ConsiderHarvestingAsStationary=no`, a vehicle collects ore or an infantryman shovels it |
| `drain` | an object with a [`DrainWeapon=yes`](/keys/drainweapon/) weapon is draining the object |
| `inrange` | the object has a target within the range of the weapon it would use on it, or [`DiscardOn.RangeOverride`](/keys/discardon.rangeoverride/) |
| `outofrange` | the object has a target at that range or beyond; an object with no weapon for its target is always out of range |
| `firing` | the object has fired [`DiscardOn.Firing.Count`](/keys/discardon.firing.count/) shots, counting weapons that fire no projectile |
| `receiveddamage` | the object has taken [`DiscardOn.ReceivedDamage.Count`](/keys/discardon.receiveddamage.count/) damaging hits from houses that [`DiscardOn.ReceivedDamage.AffectsHouse`](/keys/discardon.receiveddamage.affectshouse/) allows, judged from the object's owner |
| `selling` | the structure is being sold |
| `undeploying` | the structure is undeploying into a vehicle |
| `invokerdie` | the invoker is removed from the game |
| `ammo` | the object's ammunition is at least [`DiscardOn.Ammo.MinimumAmount`](/keys/discardon.ammo.minimumamount/) and at most [`DiscardOn.Ammo.MaximumAmount`](/keys/discardon.ammo.maximumamount/); -1 leaves either bound open, so with both at -1 the effect is discarded at once |
| `health` | the object's share of health is above [`DiscardOn.Health.AbovePercent`](/keys/discardon.health.abovepercent/) and at most [`DiscardOn.Health.BelowPercent`](/keys/discardon.health.belowpercent/); the default `BelowPercent` of -1 never passes |
| `ownerchange` | the object changes owner, as [`DiscardOn.OwnerChange.HumanToComputer`](/keys/discardon.ownerchange.humantocomputer/) and [`DiscardOn.OwnerChange.ComputerToHuman`](/keys/discardon.ownerchange.computertohuman/) allow |
| `mission` | the object's mission is in [`DiscardOn.Missions`](/keys/discardon.missions/), or for an object of a house no player controls in [`DiscardOn.AIMissions`](/keys/discardon.aimissions/) when that is set |
| `landtype` | the object's cell has a land type in [`DiscardOn.LandTypes`](/keys/discardon.landtypes/) |
| `sequence` | an infantryman plays a sequence in [`DiscardOn.Sequences`](/keys/discardon.sequences/), or with [`DiscardOn.Sequences.Immediate=no`](/keys/discardon.sequences.immediate/#scope-attacheffecttype) changes from one to another sequence |

Shots and hits are counted only while a working effect on the object ends on them. With `DiscardOn.ConsiderHarvestingAsStationary=no`, a still object sent to harvest the Tiberium it stands on, but not yet harvesting, meets no condition at all until it starts. The `[General]` keys [`DiscardOn.MoveBasedOnDestination`](/keys/discardon.movebasedondestination/#scope-global-rules), [`DiscardOn.ConsiderHarvestingAsStationary`](/keys/discardon.considerharvestingasstationary/#scope-global-rules) and [`DiscardOn.Sequences.Immediate`](/keys/discardon.sequences.immediate/#scope-global-rules) give the values for types that do not set them.

### Removing

A weapon's or warhead's `AttachEffect.RemoveTypes` removes the instance of a type that is not cumulative, and every instance of a cumulative one. For a cumulative type, the matching entry of [`AttachEffect.CumulativeRemoveMinCounts`](/keys/attacheffect.cumulativeremovemincounts/#scope-warheadtype) removes nothing unless at least that many instances are working, and the matching entry of [`AttachEffect.CumulativeRemoveMaxCounts`](/keys/attacheffect.cumulativeremovemaxcounts/#scope-warheadtype) removes at most that many. Entries match the listed types in order, and a type past the end of a list takes the last entry. `AttachEffect.RemoveGroups` removes in the same way each type of the object's effects that is in any of the groups; the count entries then match those types in the order the object holds the effects.

### Expire weapons

The `ExpireWeapon` goes off at the object's centre, aimed at the object, with the weapon's damage. It belongs to the object and its owner, or with [`ExpireWeapon.UseInvokerAsOwner=yes`](/keys/expireweapon.useinvokerasowner/) to the invoker, or to the invoker's house once the invoker is gone. With [`ExpireWeapon.CumulativeOnlyOnce=yes`](/keys/expireweapon.cumulativeonlyonce/), a cumulative type fires once on death, on `expire` and `remove` only when no other instance of it is still working, and on `discard` not at all while the discarded instance works.

## Changing type

When a vehicle deploys into a structure or a structure undeploys, the new object takes over the effects of the old one that [`AllowTransfer`](/keys/allowtransfer/#scope-attacheffecttype) lets move: by default every effect except those the old object's own type attached, which the new object's type attaches again for itself. An effect the new object's type does not suit, by `AffectTypes`, `IgnoreTypes` or `AffectsTarget`, does not move. A type the new object already has is not added twice: a type that is not cumulative, or a cumulative one at its `Cumulative.MaxCount`, keeps the longer duration of the two. A moved effect keeps its duration and delays, and when the old object was its invoker or source the new one is.

When an Ares conversion changes an object's type where it stands, an effect ends, setting off its `ExpireWeapon` for expiry, unless the new type suits it and either [`AllowTransfer.Convert`](/keys/allowtransfer.convert/#scope-attacheffecttype) (else `AllowTransfer`) lets it stay or the new type's `AttachEffect.AttachTypes` lists it. The new type's own effects are then attached, and a type the object already has takes the longer duration.

## Open-topped transports

[`OpenTopped.UseTransportRangeModifiers=yes`](/keys/opentopped.usetransportrangemodifiers/) on a transport makes a passenger firing out of it use the transport's `WeaponRange.Multiplier` and `WeaponRange.ExtraRange` effects in place of its own. [`OpenTopped.CheckTransportDisableWeapons=yes`](/keys/opentopped.checktransportdisableweapons/) makes a passenger hold fire while an active `DisableWeapons` effect holds the transport's weapons. Both default to the `[General]` keys of the same names, which default to no.

## Keys this engine does not read

`DiscardOn.OwnerChange.IgnoreRevertOnExit` is not read.
