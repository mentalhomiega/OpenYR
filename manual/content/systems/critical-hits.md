---
title: Critical hits
summary: "Phobos Crit keys that give a warhead a chance to deal extra damage, or set off a second warhead, on the objects its projectile bursts on."
category: combat-targeting
keys:
  - Crit.Chance
  - Crit.ApplyChancePerTarget
  - Crit.ExtraDamage
  - Crit.ExtraDamage.ApplyFirepowerMult
  - Crit.Warhead
  - Crit.Warhead.FullDetonation
  - Crit.AffectsTarget
  - Crit.AffectsHouse
  - Crit.AffectsBelowPercent
  - Crit.AffectsAbovePercent
  - Crit.AnimList
  - Crit.AnimList.PickRandom
  - Crit.AnimList.CreateAll
  - Crit.ActiveChanceAnims
  - Crit.AnimOnAffectedTargets
  - Crit.SuppressWhenIntercepted
  - ImmuneToCrit
  - VeteranCritChance
---

A warhead with a [`Crit.Chance`](/keys/crit.chance/) above 0 can deal a critical hit where its projectile bursts: [`Crit.ExtraDamage`](/keys/crit.extradamage/) more damage to each object it hits, or a [`Crit.Warhead`](/keys/crit.warhead/) set off on each of them. The keys follow the Phobos documentation's [critical hits](https://phobos.readthedocs.io/en/latest/New-or-Enhanced-Logics.html#chance-based-extra-damage-or-warhead-detonation-critical-hits) section; this page describes what this engine does with them. A warhead without `Crit.Chance` makes no random rolls, so rules without the keys play as before.

```ini title="rulesmd.ini"
[MyArmorPiercer] ; example Warhead
Crit.Chance=25%
Crit.ExtraDamage=100
Crit.AffectsTarget=units
Crit.AnimList=TWLT026
```

Critical hits come only from a projectile's burst. That includes a full detonation of an [`ExtraWarheads`](/keys/extrawarheads/) entry or of a `Crit.Warhead`, which bursts a projectile of its own. Warhead damage dealt without a projectile, such as an `ExtraWarheads` entry with `ExtraWarheads.FullDetonation=no` or an animation's damage, has no critical hits.

## Which objects can be hit

A warhead without `CellSpread` can hit only the object its projectile was fired at, when the burst is within 64 leptons of that object's centre. A warhead with `CellSpread` can hit every object whose centre is within that many cells of the burst, measured in three dimensions, whoever owns it. Objects inside a transport or a building cannot be hit.

A critical hit lands on an object only when all of these hold:

- it is alive and not being warped out by a temporal weapon;
- the warhead's `AffectsAllies`, `AffectsOwner` and `AffectsEnemies` allow its owner, judged from the house that fired the projectile;
- with `EffectsRequireVerses=yes`, the default, the warhead's `Verses` against its armor are not 0%;

- its type is not [`ImmuneToCrit=yes`](/keys/immunetocrit/#scope-aircrafttype) and it does not have the `CRITIMMUNE` [veteran ability](/systems/veterancy/);
- it has no [shield](/systems/shields/) whose type is [`ImmuneToCrit=yes`](/keys/immunetocrit/#scope-shieldtype), or that shield is broken or without power;
- its share of health is above [`Crit.AffectsAbovePercent`](/keys/crit.affectsabovepercent/) and at most [`Crit.AffectsBelowPercent`](/keys/crit.affectsbelowpercent/); an object with no strength left passes when `Crit.AffectsAbovePercent` is 0 or less;
- [`Crit.AffectsHouse`](/keys/crit.affectshouse/) allows its owner, judged from the house that fired the projectile; a projectile without a house skips this test;
- [`Crit.AffectsTarget`](/keys/crit.affectstarget/) lists its kind, with aircraft counted as `units`, and, when the list names `land` or `water`, the ground under it matches.

With [`Crit.SuppressWhenIntercepted=yes`](/keys/crit.suppresswhenintercepted/#scope-warheadtype), a projectile that an [interceptor](/systems/interception/) shot down deals no critical hits when it bursts.

## The chance

The chance is `Crit.Chance`, written as `25%` or `0.25`. A firer with the `CRITCHANCE` veteran ability multiplies it by its [`VeteranCritChance`](/keys/veterancritchance/#scope-aircrafttype), or by the `[General]` value when its type does not set one; a negative multiplier makes the chance 0.

The firer's [attached effects](/systems/attached-effect-types/) then change it. Each active effect whose [`Crit.AllowWarheads`](/keys/crit.allowwarheads/) and [`Crit.DisallowWarheads`](/keys/crit.disallowwarheads/) allow the warhead multiplies the chance by its [`Crit.Multiplier`](/keys/crit.multiplier/), a negative one counting as 0, and the [`Crit.ExtraChance`](/keys/crit.extrachance/) values of those effects are added at the end. An effect can therefore give a warhead with `Crit.Chance=0` critical hits.

A warhead deals no critical hits and makes no rolls, whatever its chance, unless it has a `Crit.ExtraDamage` above 0, a `Crit.Warhead`, a `Crit.AnimList` or `Crit.ActiveChanceAnims`. When the final chance is 0 or less, no roll is made.

One roll decides for every object the burst reaches. With [`Crit.ApplyChancePerTarget=yes`](/keys/crit.applychancepertarget/#scope-warheadtype), each object gets its own roll. The rolls use the game's synchronised random numbers, so every player in a multiplayer game sees the same hits. A chance of 1 or more always lands.

## The extra damage

Critical hits are dealt before the warhead's own damage, so the health limits judge an object before the burst hurts it.

Without `Crit.Warhead`, each object takes `Crit.ExtraDamage` with the projectile's own warhead, adjusted by that warhead's `Verses` against its armor, and a shield takes its share first. With `Crit.Warhead`, that warhead goes off at each object's centre with `Crit.ExtraDamage` as its damage, aimed at the object. It shows its own animation, light and debris and can deal its own critical hits, unless [`Crit.Warhead.FullDetonation=no`](/keys/crit.warhead.fulldetonation/) makes it deal blast damage only. Either way its `CellSpread` can reach other objects too. A chain of `Crit.Warhead` values that leads back to a warhead whose critical hits are being dealt stops there.

With [`Crit.ExtraDamage.ApplyFirepowerMult=yes`](/keys/crit.extradamage.applyfirepowermult/#scope-warheadtype), the damage is multiplied by the firer's firepower bonuses as they stand when the projectile bursts, with the fraction dropped: its house and object firepower, attached effects, and the veteran firepower ability. A projectile whose firer is gone deals the plain damage.

## Animations

[`Crit.ActiveChanceAnims`](/keys/crit.activechanceanims/) plays at the burst whenever the warhead's chance is above 0, whether or not a hit lands. With more than one listed, one is picked at random.

When a critical hit lands on at least one object, the burst's animation comes from [`Crit.AnimList`](/keys/crit.animlist/) instead of `AnimList`. It is picked by damage as `AnimList` is, or at random with [`Crit.AnimList.PickRandom=yes`](/keys/crit.animlist.pickrandom/) or when `AnimList` would pick at random. With [`Crit.AnimList.CreateAll=yes`](/keys/crit.animlist.createall/) every animation in the list plays. A conventional warhead bursting on water still shows its splash.

With [`Crit.AnimOnAffectedTargets=yes`](/keys/crit.animonaffectedtargets/#scope-warheadtype), the burst keeps its `AnimList` animation and `Crit.AnimList` plays on each object a critical hit lands on instead: its first entry, a random entry with `Crit.AnimList.PickRandom=yes` or `EMEffect=yes`, or every entry with `Crit.AnimList.CreateAll=yes`.
