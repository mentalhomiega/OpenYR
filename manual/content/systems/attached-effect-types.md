---
title: Attached effect types
summary: "Phobos AttachEffectTypes: named effects that object types, weapons and warheads put on objects, changing their firepower, armor, speed, reload, range, cloaking and critical hits until they expire or are discarded."
category: combat-targeting
keys:
  - AttachEffect.AttachTypes
  - AttachEffect.DurationOverrides
  - AttachEffect.Delays
  - AttachEffect.InitialDelays
  - AttachEffect.RecreationDelays
  - AttachEffect.CumulativeSourceMaxCount
  - AttachEffect.CumulativeRefreshAll
  - AttachEffect.CumulativeRefreshAll.OnAttach
  - AttachEffect.CumulativeRefreshSameSourceOnly
  - AttachEffect.ReplaceLongerDuration
  - AttachEffect.RemoveTypes
  - AttachEffect.RemoveGroups
  - AttachEffect.CumulativeRemoveMinCounts
  - AttachEffect.CumulativeRemoveMaxCounts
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
  - Groups
related:
  - type: system
    id: attach-effects
  - type: system
    id: critical-hits
  - type: system
    id: cloaking
---

An attached effect type is a named section of Phobos keys that describes a timed effect. An object type keeps its effects on itself, a weapon puts them on the object it is fired at, and a warhead puts them on each object its projectile bursts on. While an effect works, it changes the object's firepower, armor, speed, reload, weapon range, cloaking or critical hit chance, can stop it firing or dying, and can show an animation. The keys follow the Phobos documentation's [attached effects](https://phobos.readthedocs.io/en/latest/New-or-Enhanced-Logics.html#attached-effects) section; this page describes what this engine does with them. Rules without these keys play as before.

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

[`Groups`](/keys/groups/) puts a type in one or more named groups, which `AttachEffect.RemoveGroups` can remove together. Group names are free text.

## Where effects come from

- **An object type.** [`AttachEffect.AttachTypes`](/keys/attacheffect.attachtypes/#scope-aircrafttype) on a vehicle, infantry, aircraft or structure type lists the effects every object of the type keeps on itself. They are attached on the object's first frame in play. [`AttachEffect.Delays`](/keys/attacheffect.delays/), [`AttachEffect.InitialDelays`](/keys/attacheffect.initialdelays/), [`AttachEffect.RecreationDelays`](/keys/attacheffect.recreationdelays/) and [`AttachEffect.DurationOverrides`](/keys/attacheffect.durationoverrides/#scope-aircrafttype) give each listed effect its own value, in list order; an effect past the end of a list takes the list's last value.
- **A weapon.** [`AttachEffect.AttachTypes`](/keys/attacheffect.attachtypes/#scope-weapontype) on a weapon attaches the effects to the object the weapon is fired at, each time it fires. This includes weapons that fire no projectile, such as spawners. A shot at the ground attaches nothing.
- **A warhead.** [`AttachEffect.AttachTypes`](/keys/attacheffect.attachtypes/#scope-warheadtype) on a warhead attaches the effects to each object its projectile bursts on, before the burst's damage and its [critical hits](/systems/critical-hits/). Without `CellSpread` only the object the projectile was fired at, within 64 leptons of the burst, is reached; with `CellSpread`, every object within that many cells. An object is left out when it is inside a transport or building, destroyed or being warped out, when the warhead's `AffectsAllies`, `AffectsOwner` or `AffectsEnemies` spares its owner, or when `EffectsRequireVerses=yes`, the default, and the warhead's `Verses` against its armor are 0%.

The object that fired the weapon or projectile is the effect's invoker, and the weapon's or projectile's warhead is its source.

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

### Limited armor multipliers

An `ArmorMultiplier` other than 1 with any of [`ArmorMultiplier.AllowWarheads`](/keys/armormultiplier.allowwarheads/), [`ArmorMultiplier.DisallowWarheads`](/keys/armormultiplier.disallowwarheads/), a [`ArmorMultiplier.Chance`](/keys/armormultiplier.chance/) below 1, an [`ArmorMultiplier.Delay`](/keys/armormultiplier.delay/) or an [`ArmorMultiplier.AffectsHouse`](/keys/armormultiplier.affectshouse/) other than `all`, or any [`ArmorMultiplier.HitAnim`](/keys/armormultiplier.hitanim/), is judged hit by hit. It applies only to a damaging hit that lands, not to the damage estimates objects use to pick targets or to a shield's `ApplyArmorMult`. For each hit it:

1. skips the hit while its delay from an earlier hit runs;
2. rolls its chance, with the game's synchronised random numbers, when the chance is below 1;
3. checks `ArmorMultiplier.AffectsHouse`, judged from the attacking house toward the object's owner;
4. checks the warhead against the two lists;
5. multiplies the damage divisor, starts its delay and plays one `HitAnim` entry, picked at random, at the object.

### Animation

[`Animation`](/keys/animation/) loops on the object while the effect works and the object is on the map and not cloaked. With [`Animation.OfflineAction=Hides`](/keys/animation.offlineaction/), the default, it is removed while a `Powered` effect does nothing, and with [`Animation.TemporalAction=Hides`](/keys/animation.temporalaction/) while a temporal weapon warps the object out. Their other values, `None`, `Temporal`, `Paused` and `PausedTemporal`, leave the animation playing. The animation belongs to the object's owner, or with [`Animation.UseInvokerAsOwner=yes`](/keys/animation.useinvokerasowner/) to the invoker's house.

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
| `move` | a vehicle, infantryman or aircraft is moving |
| `stationary` | a vehicle, infantryman or aircraft is not moving; harvesting counts as not moving |
| `firing` | the object has fired [`DiscardOn.Firing.Count`](/keys/discardon.firing.count/) shots, counting weapons that fire no projectile |
| `receiveddamage` | the object has taken [`DiscardOn.ReceivedDamage.Count`](/keys/discardon.receiveddamage.count/) damaging hits from houses that [`DiscardOn.ReceivedDamage.AffectsHouse`](/keys/discardon.receiveddamage.affectshouse/) allows, judged from the object's owner |
| `selling` | the structure is being sold |
| `undeploying` | the structure is undeploying into a vehicle |
| `invokerdie` | the invoker is removed from the game |
| `ammo` | the object's ammunition is at least [`DiscardOn.Ammo.MinimumAmount`](/keys/discardon.ammo.minimumamount/) and at most [`DiscardOn.Ammo.MaximumAmount`](/keys/discardon.ammo.maximumamount/); -1 leaves either bound open, so with both at -1 the effect is discarded at once |
| `health` | the object's share of health is above [`DiscardOn.Health.AbovePercent`](/keys/discardon.health.abovepercent/) and at most [`DiscardOn.Health.BelowPercent`](/keys/discardon.health.belowpercent/); the default `BelowPercent` of -1 never passes |
| `ownerchange` | the object changes owner, as [`DiscardOn.OwnerChange.HumanToComputer`](/keys/discardon.ownerchange.humantocomputer/) and [`DiscardOn.OwnerChange.ComputerToHuman`](/keys/discardon.ownerchange.computertohuman/) allow |

Shots and hits are counted only while a working effect on the object ends on them. The Phobos conditions `drain`, `inrange`, `outofrange`, `harvesting`, `mission`, `landtype` and `sequence` are read and never discard an effect.

### Removing

A weapon's or warhead's `AttachEffect.RemoveTypes` removes the instance of a type that is not cumulative, and every instance of a cumulative one. For a cumulative type, the matching entry of [`AttachEffect.CumulativeRemoveMinCounts`](/keys/attacheffect.cumulativeremovemincounts/#scope-warheadtype) removes nothing unless at least that many instances are working, and the matching entry of [`AttachEffect.CumulativeRemoveMaxCounts`](/keys/attacheffect.cumulativeremovemaxcounts/#scope-warheadtype) removes at most that many. Entries match the listed types in order, and a type past the end of a list takes the last entry. `AttachEffect.RemoveGroups` removes in the same way each type of the object's effects that is in any of the groups; the count entries then match those types in the order the object holds the effects.

### Expire weapons

The `ExpireWeapon` goes off at the object's centre, aimed at the object, with the weapon's damage. It belongs to the object and its owner, or with [`ExpireWeapon.UseInvokerAsOwner=yes`](/keys/expireweapon.useinvokerasowner/) to the invoker, or to the invoker's house once the invoker is gone. With [`ExpireWeapon.CumulativeOnlyOnce=yes`](/keys/expireweapon.cumulativeonlyonce/), a cumulative type fires once on death, on `expire` and `remove` only when no other instance of it is still working, and on `discard` not at all while the discarded instance works.

## Keys this engine does not read

The Phobos keys for tints, laser trails, reflected damage, cumulative animations, animation draw offsets and `Animation.HideIfAttachedWith`, effect transfer, country effects, `AttachEffect.Required*` and `AttachEffect.Disallowed*` weapon conditions, and the `DiscardOn` range, mission, land type and sequence settings are not read. An object that changes type keeps the effects of its old type.
