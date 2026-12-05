---
title: Shields
summary: "A second strength pool with its own armor that a Phobos ShieldType gives an object, which takes hits before the object does, breaks, and can heal and come back."
category: combat-targeting
keys:
  - ShieldType
  - ShieldApplyArmorMult
  - InitialStrength
  - InheritArmorFromTechno
  - InheritArmor.Allowed
  - InheritArmor.Disallowed
  - ApplyArmorMult
  - AbsorbOverDamage
  - AbsorbPercent
  - PassPercent
  - ReceivedDamage.Minimum
  - ReceivedDamage.Maximum
  - ImmuneToBerserk
  - ImmuneToCrit
  - Respawn
  - Respawn.Rate
  - Respawn.RestartInCombat
  - Respawn.RestartInCombatDelay
  - Respawn.Anim
  - Respawn.Weapon
  - SelfHealing.RestartInCombat
  - SelfHealing.RestartInCombatDelay
  - SelfHealing.EnabledBy
  - BreakAnim
  - BreakWeapon
  - HitAnim
  - HitFlash
  - HitFlash.FixedSize
  - HitFlash.Red
  - HitFlash.Green
  - HitFlash.Blue
  - HitFlash.Black
  - Shield.Penetrate
  - Shield.Penetrate.Types
  - Shield.Break
  - Shield.Break.Types
  - Shield.AffectTypes
  - Shield.AbsorbPercent
  - Shield.PassPercent
  - Shield.ReceivedDamage.Minimum
  - Shield.ReceivedDamage.Maximum
  - Shield.ReceivedDamage.MinMultiplier
  - Shield.ReceivedDamage.MaxMultiplier
  - Shield.BreakAnim
  - Shield.BreakWeapon
  - Shield.HitAnim
  - Shield.SkipHitAnim
  - Shield.HitFlash
  - Pips
  - Pips.Building
  - Pips.Background
  - Pips.Building.Empty
  - Pips.HideIfNoStrength
  - BracketDelta
  - ConditionYellow
  - ConditionRed
  - Shield.ConditionYellow
  - Shield.ConditionRed
  - Pips.Shield
  - Pips.Shield.Building
  - Pips.Shield.Background
  - Pips.Shield.Building.Empty
  - IdleAnim
  - IdleAnim.ConditionYellow
  - IdleAnim.ConditionRed
  - IdleAnimDamaged
  - IdleAnimDamaged.ConditionYellow
  - IdleAnimDamaged.ConditionRed
  - IdleAnim.OfflineAction
  - IdleAnim.TemporalAction
  - AllowTransfer
  - AllowTransfer.Convert
  - Tint.Color
  - Tint.Intensity
  - Tint.VisibleToHouses
  - Shield.AttachTypes
  - Shield.RemoveTypes
  - Shield.RemoveAll
  - Shield.ReplaceOnly
  - Shield.ReplaceNonRespawning
  - Shield.MinimumReplaceDelay
  - Shield.InheritStateOnReplace
  - Shield.Respawn.Duration
  - Shield.Respawn.Amount
  - Shield.Respawn.Rate
  - Shield.Respawn.RestartInCombat
  - Shield.Respawn.RestartInCombatDelay
  - Shield.Respawn.RestartTimer
  - Shield.Respawn.Anim
  - Shield.Respawn.Weapon
  - Shield.Respawn.Types
  - Shield.SelfHealing.Duration
  - Shield.SelfHealing.Amount
  - Shield.SelfHealing.Rate
  - Shield.SelfHealing.RestartInCombat
  - Shield.SelfHealing.RestartInCombatDelay
  - Shield.SelfHealing.RestartTimer
  - Shield.SelfHealing.Types
related:
  - type: key
    id: Strength
    scope: shieldtype
  - type: key
    id: Armor
    scope: shieldtype
  - type: key
    id: Powered
    scope: shieldtype
  - type: key
    id: SelfHealing
    scope: shieldtype
  - type: key
    id: SelfHealing.Rate
    scope: shieldtype
  - type: system
    id: attach-effects
---

A shield is a second pool of strength, with an armor of its own, that takes the hits aimed at an object before the object does. A techno type gets one with the Phobos key [`ShieldType`](/keys/shieldtype/), which names a shield type. The keys follow the Phobos documentation's [Shields](https://phobos.readthedocs.io/en/latest/New-or-Enhanced-Logics.html#shields) section; this page describes what this engine does with them.

```ini title="rulesmd.ini"
[ShieldTypes]
0=LightBarrier

[LightBarrier] ; example ShieldType
Strength=200
Armor=special_1
Respawn=50%
Respawn.Rate=0.5    ; half a game minute, 450 frames
SelfHealing=10
SelfHealing.Rate=0.1

[MYTANK] ; example VehicleType
ShieldType=LightBarrier
```

## Shield types

A shield type is a section of `rulesmd.ini`. List it in `[ShieldTypes]`; a name that only a `ShieldType` or `Shield.*.Types` key uses is a shield type too, read from its section if the file has one. A map can change the keys of a shield type in its own section. A shield type with a [`Strength`](/keys/strength/#scope-shieldtype) of 0, the default, gives no shield, so an object whose type names it, or names an unknown section, has none.

An object starts with its shield at [`InitialStrength`](/keys/initialstrength/), or at full strength when that key is not set. A vehicle that deploys into a structure, or a structure that undeploys, becomes a new object, which starts with its new type's shield; the state of the old shield is lost.

The engine draws no strength bar for a shield and plays no idle animation on it.

## Taking hits

A shield is active while it has strength left and, for a [`Powered=yes`](/keys/powered/#scope-shieldtype) shield, while its object has power. An active shield takes its share of every hit on its object, healing included, except:

- a hit that ignores armor;
- any hit while the object is under the Iron Curtain or a Force Shield, or is being erased by a temporal weapon;
- any hit on an object whose type is [`Immune=yes`](/keys/immune/);
- a hit from an object of the same type and owner, when the type is `TypeImmune=yes`;
- a hit from a warhead that goes through the shield: one with [`Shield.Penetrate=yes`](/keys/shield.penetrate/), or a `Psychedelic=yes` warhead unless the shield type is [`ImmuneToBerserk=yes`](/keys/immunetoberserk/#scope-shieldtype). [`Shield.Penetrate.Types`](/keys/shield.penetrate.types/) limits both to the shield types it lists.

Those hits reach the object as if it had no shield.

An active shield of an [`ImmuneToCrit=yes`](/keys/immunetocrit/#scope-shieldtype) type also keeps [critical hits](/systems/critical-hits/) off its object.

For any other hit, the shield takes the damage that the warhead's `Verses` against the shield armor and the distance from the blast leave, times [`AbsorbPercent`](/keys/absorbpercent/), held between [`ReceivedDamage.Minimum`](/keys/receiveddamage.minimum/) and [`ReceivedDamage.Maximum`](/keys/receiveddamage.maximum/). The object takes [`PassPercent`](/keys/passpercent/) of the hit's damage before armor, and its own armor then applies to that share as usual. With the defaults, the shield takes the whole hit and the object takes nothing.

| Case | Shield | Object |
|---|---|---|
| The shield's damage is less than its strength | Loses that much | Takes the `PassPercent` share |
| The shield's damage is at least its strength | Breaks | Takes the `PassPercent` share and the damage left over |
| Healing, shield not full | Heals by the healing after its armor, up to full | Takes nothing |
| Healing, shield full | Unchanged | Is healed as usual |
| The warhead does not affect the object's owner, or is a temporal warhead | Takes only a `ReceivedDamage.Minimum` | Takes nothing |

The damage left over when a shield breaks is the shield's damage before the clamp, less the strength it had, turned back into damage before armor by dividing by the warhead's `Verses` against the shield armor. The object's armor then applies to it. [`AbsorbOverDamage=yes`](/keys/absorboverdamage/) keeps the left-over damage from the object. A shield armor the warhead has 0% against stops the hit unless `ReceivedDamage.Minimum` is above 0, and then nothing is left over.

A hit the shield leaves nothing of does no damage to the object. It is not raised to the one point that a hit of less than one point otherwise does.

[`ApplyArmorMult=yes`](/keys/applyarmormult/), or [`ShieldApplyArmorMult=yes`](/keys/shieldapplyarmormult/) for a shield type that does not set it, divides the damage by the object's armor multipliers before the shield armor applies: its country's armor bonus for its kind, its `ArmorBias`, its [attached effects](/systems/attach-effects/) and its veteran armor. The left-over damage after a break is multiplied by them again.

A warhead can change a shield's figures for its own hits: [`Shield.AbsorbPercent`](/keys/shield.absorbpercent/) and [`Shield.PassPercent`](/keys/shield.passpercent/) replace the shield type's values for the shield types that [`Shield.AffectTypes`](/keys/shield.affecttypes/) lists, or for every type when it lists none. [`Shield.ReceivedDamage.Minimum`](/keys/shield.receiveddamage.minimum/) and [`.Maximum`](/keys/shield.receiveddamage.maximum/) replace the limits for any shield type, and [`Shield.ReceivedDamage.MinMultiplier`](/keys/shield.receiveddamage.minmultiplier/) and [`.MaxMultiplier`](/keys/shield.receiveddamage.maxmultiplier/) scale them.

### What a hit shows

A hit that damages the shield without breaking it plays a random one of the warhead's [`Shield.HitAnim`](/keys/shield.hitanim/), or else of the shield type's [`HitAnim`](/keys/hitanim/), at the object's centre; [`Shield.SkipHitAnim=yes`](/keys/shield.skiphitanim/) plays none. With [`HitFlash=yes`](/keys/hitflash/) it also makes a light flash, unless the warhead is [`Shield.HitFlash=no`](/keys/shield.hitflash/). The flash is as large as for twice the shield's damage, or [`HitFlash.FixedSize`](/keys/hitflash.fixedsize/); [`HitFlash.Red`](/keys/hitflash.red/), [`.Green`](/keys/hitflash.green/) and [`.Blue`](/keys/hitflash.blue/) leave out colour channels, and [`HitFlash.Black`](/keys/hitflash.black/) keeps the plain flash whatever they say.

A hit that damages the shield also makes a cloaked object shimmer, unless `DecloakDamagedTargets` turns that off for the warhead.

### Breaking

A shield breaks when a hit empties it, when its own self-healing drains it to nothing, or when a [`Shield.Break=yes`](/keys/shield.break/) warhead hits it while it is active. `Shield.Break` acts before the hit's damage, so the object then takes the whole hit; it needs a `Verses` above 0% against the shield armor unless the warhead is `EffectsRequireVerses=no`, and [`Shield.Break.Types`](/keys/shield.break.types/) limits it to the shield types it lists.

A breaking shield plays a random one of the warhead's [`Shield.BreakAnim`](/keys/shield.breakanim/), or else of the shield type's [`BreakAnim`](/keys/breakanim/), and sets off the warhead's [`Shield.BreakWeapon`](/keys/shield.breakweapon/), or else the type's [`BreakWeapon`](/keys/breakweapon/), at the object, with the object as the firer and the weapon's own `Damage`.

## Targeting

While a shield is active, the object counts as having the shield's armor when another object decides whether and how to attack it: when it picks its weapon, picks targets on its own, checks an order to fire, decides whether to strike back, and rates the threat. A unit whose first weapon has 0% against the shield armor uses its second weapon, when it has one. A warhead that goes through the shield is judged against the object's own armor.

The shield's armor is its type's [`Armor`](/keys/armor/#scope-shieldtype). With [`InheritArmorFromTechno=yes`](/keys/inheritarmorfromtechno/) the shield has the object's own armor instead, for an object type that [`InheritArmor.Allowed`](/keys/inheritarmor.allowed/) lists (or any type when it lists none) and [`InheritArmor.Disallowed`](/keys/inheritarmor.disallowed/) does not.

## Recovering

A broken shield comes back after [`Respawn.Rate`](/keys/respawn.rate/) game minutes of 900 frames each, with the strength [`Respawn`](/keys/respawn/) gives, and plays a random one of [`Respawn.Anim`](/keys/respawn.anim/) and sets off [`Respawn.Weapon`](/keys/respawn.weapon/) at the object. A shield that is not broken heals by [`SelfHealing`](/keys/selfhealing/#scope-shieldtype) points every [`SelfHealing.Rate`](/keys/selfhealing.rate/#scope-shieldtype) game minutes up to full strength; a negative amount drains it instead, and can break it. A rate of 0 respawns or heals at once.

`Respawn` and `SelfHealing` take a share of the shield's strength for a value from -1 to 1, such as `50%` or `0.5`, rounded to the nearest point, and a number of points for any other value, with its fraction dropped. A value of 0, the default, turns the feature off. One point per step therefore needs a value above 1 and below 2, such as `1.1`.

A hit holds back recovery under [`Respawn.RestartInCombat`](/keys/respawn.restartincombat/) and [`SelfHealing.RestartInCombat`](/keys/selfhealing.restartincombat/), both on by default. The hit must carry damage, must not be `Psychedelic=yes`, and must either cost the object or its shield something or have a `Verses` against the armor it meets that, times the damage, comes to at least 1. With [`Respawn.RestartInCombatDelay`](/keys/respawn.restartincombatdelay/) or [`SelfHealing.RestartInCombatDelay`](/keys/selfhealing.restartincombatdelay/) above 0, that recovery stops and starts again from the beginning that many frames after the last such hit. Without a delay, the countdown of the recovery under way starts again from the beginning.

Recovery pauses, and keeps the time it has left, while:

- a `Powered=yes` shield is off line: its object is shut down, as a vehicle whose power source is gone is, or is stunned by an EMP, or is a structure that is switched off or short of power. An off-line shield takes no hits either;
- its owner has no working structure of a type that [`SelfHealing.EnabledBy`](/keys/selfhealing.enabledby/) lists, when the list is not empty. A working structure is built, powered and not being sold.

The countdowns keep running while the object is off the map, such as inside a transport, so a shield can come back the moment the object leaves it.


## Strength bar

A selected or hovered object with a shield draws a second bar for it, three pixels above its health bar. A vehicle, aircraft or soldier gets 17 pips (8 for a soldier) of the [`Pips`](/keys/pips/) frame, drawn from the same left edge as the health bar. With the object selected, the frame sheet that [`Pips.Background`](/keys/pips.background/) names draws a border behind them. A structure gets a row of pips parallel to its health pips, six pixels left and three up from the first of them, with the frames of [`Pips.Building`](/keys/pips.building/) and empty pips of [`Pips.Building.Empty`](/keys/pips.building.empty/).

The number of full pips is the shield's share of its `Strength` rounded to the nearest pip, and at least one while the shield is up. A shield that is off line or down fills no pip. A shield that is down and cannot come back (no `Respawn`, and no [`Shield.Respawn.Amount`](/keys/shield.respawn.amount/) in force) draws no bar, and with [`Pips.HideIfNoStrength=yes`](/keys/pips.hideifnostrength/) a shield that is down hides it too.

The frames follow the shield's condition: green above the [`ConditionYellow`](/keys/conditionyellow/#scope-shieldtype) share of its strength, yellow above the [`ConditionRed`](/keys/conditionred/#scope-shieldtype) share, red at or below it. Each threshold is the type's, else the `[AudioVisual]` [`Shield.ConditionYellow`](/keys/shield.conditionyellow/) or [`Shield.ConditionRed`](/keys/shield.conditionred/), else the object threshold of the same name. The frame is the type's [`Pips`](/keys/pips/) when it sets one, else [`Pips.Shield`](/keys/pips.shield/) (or [`Pips.Shield.Building`](/keys/pips.shield.building/)), else frame 16 of pips.shp (frame 5 for a structure). [`BracketDelta`](/keys/bracketdelta/) moves the bar of an object that is not a structure.

## Idle animation

A shield type with [`IdleAnim`](/keys/idleanim/#scope-shieldtype) runs that animation, looping, on the object while the shield is up. [`IdleAnim.ConditionYellow`](/keys/idleanim.conditionyellow/) and [`IdleAnim.ConditionRed`](/keys/idleanim.conditionred/) replace it at the matching shield condition, red falling back to yellow and yellow to the plain entry. While the object's own health is at or below `ConditionYellow`, the [`IdleAnimDamaged`](/keys/idleanimdamaged/#scope-shieldtype) entries take the place of the `IdleAnim` entries when they name an animation. The animation changes when either condition changes.

The animation is removed when the shield goes down and when the object leaves the map or cloaks. By default it is also removed while the shield is off line ([`IdleAnim.OfflineAction`](/keys/idleanim.offlineaction/)) or the object is held by a temporal weapon ([`IdleAnim.TemporalAction`](/keys/idleanim.temporalaction/)). Those two keys can instead pause it, draw it as warped, or both.

## Tint

While a shield is up, its type's [`Tint.Color`](/keys/tint.color/#scope-shieldtype) is added to the colours the object is drawn with and [`Tint.Intensity`](/keys/tint.intensity/#scope-shieldtype) to its brightness. The local player sees the tint when its relation to the object's owner is in [`Tint.VisibleToHouses`](/keys/tint.visibletohouses/#scope-shieldtype). The tint changes only the picture. Attached effects tint objects the same way, and an object's shield and effects combine: the colours bit by bit and the intensities by adding them.

## Attaching and removing

A warhead with the `Shield.RemoveTypes`, `Shield.AttachTypes` and related keys acts on each object a burst reaches, before it deals its damage, in this order:

1. [`Shield.RemoveTypes`](/keys/shield.removetypes/) takes a shield of a listed type, and [`Shield.RemoveAll=yes`](/keys/shield.removeall/) takes any. The object's own `ShieldType` is not restored.
2. [`Shield.AttachTypes`](/keys/shield.attachtypes/) gives the first listed type, at its starting strength, to an object that now has no shield. [`Shield.ReplaceOnly=yes`](/keys/shield.replaceonly/) gives it only where step 1 took a shield, picking the type at the removed shield's place in the remove list (the last when the lists differ in length), or the first type for a shield taken by `Shield.RemoveAll`. [`Shield.ReplaceNonRespawning=yes`](/keys/shield.replacenonrespawning/) also lets it replace a shield that is down and cannot come back, [`Shield.MinimumReplaceDelay`](/keys/shield.minimumreplacedelay/) frames after it broke. [`Shield.InheritStateOnReplace=yes`](/keys/shield.inheritstateonreplace/) gives a replacement of `Shield.ReplaceOnly` the share of strength the removed shield had, with its timers started afresh.
3. The respawn and self-healing overrides below.

The warhead needs a `Verses` above 0% against the object's armor, unless it is `EffectsRequireVerses=no`, and only an object it would harm by its `AffectsAllies`, `AffectsOwner` and `AffectsEnemies` is reached. A shield attached this way moves with its object when the object changes type, unless its type says otherwise.

## Warhead overrides

A hit by a warhead with [`Shield.Respawn.Duration`](/keys/shield.respawn.duration/) or [`Shield.SelfHealing.Duration`](/keys/shield.selfhealing.duration/) above 0 replaces the shield type's respawn or self-healing figures for that many frames, counted again by every later hit that carries the keys. The warhead's `Amount`, `Rate`, `RestartInCombat` and `RestartInCombatDelay` replace the type's when set (an amount of 0 or less and a negative rate or delay keep the type's), and [`Shield.Respawn.Anim`](/keys/shield.respawn.anim/) and [`Shield.Respawn.Weapon`](/keys/shield.respawn.weapon/) replace the type's respawn animation and weapon. The `Types` lists, or else [`Shield.AffectTypes`](/keys/shield.affecttypes/), limit which shield types are affected.

A recovery wait that is running keeps the share it has done when the rate changes, at the start of the override and again when it ends. With `Shield.Respawn.RestartTimer=yes` or `Shield.SelfHealing.RestartTimer=yes` the wait starts again from the beginning instead, unless a combat delay is holding it. A warhead whose `Duration` is 0 does nothing unless it sets `RestartTimer`. When an override ends on a shield type that has no respawn or self-healing, the wait stops.

## Changing type

When a vehicle deploys into a structure, a structure undeploys, or an Ares conversion changes an object's type, the shield goes through these rules:

- An object that had no shield gets the new type's `ShieldType`, if it names one.
- A shield that [`AllowTransfer`](/keys/allowtransfer/#scope-shieldtype) lets move (or [`AllowTransfer.Convert`](/keys/allowtransfer.convert/#scope-shieldtype) for a conversion) goes with the object whatever the new type names. By default a shield that a warhead attached moves and one the object's own type gave does not.
- A shield that may not move gives its strength share, its timers and its state to the shield of the new type's `ShieldType`, or ends when that names none.
- A shield of another strength keeps its share of it, rounded to the nearest point. One that is down stays down, as does one whose share rounds to nothing. Timers that run go on at the new type's rates, keeping their share of the wait, and a type with no respawn or self-healing stops them. A running warhead override and a combat delay carry over as they are.

The shield's idle animation is made again for the new object.
