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
- a hit from an object of the same type and owner, when the type is `TypeImmune=yes`;
- a hit from a warhead that goes through the shield: one with [`Shield.Penetrate=yes`](/keys/shield.penetrate/), or a `Psychedelic=yes` warhead unless the shield type is [`ImmuneToBerserk=yes`](/keys/immunetoberserk/). [`Shield.Penetrate.Types`](/keys/shield.penetrate.types/) limits both to the shield types it lists.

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
