---
title: Projectile interception
summary: "Phobos interceptors that find Interceptable projectiles in their guard range, shoot at them, and shoot them down or change what they do."
category: weapons-projectiles
keys:
  - Interceptor
  - Interceptor.Weapon
  - Interceptor.TargetingDelay
  - Interceptor.CanTargetHouses
  - Interceptor.GuardRange
  - Interceptor.RookieGuardRange
  - Interceptor.VeteranGuardRange
  - Interceptor.EliteGuardRange
  - Interceptor.MinimumGuardRange
  - Interceptor.RookieMinimumGuardRange
  - Interceptor.VeteranMinimumGuardRange
  - Interceptor.EliteMinimumGuardRange
  - Interceptor.DeleteOnIntercept
  - Interceptor.WeaponOverride
  - Interceptor.WeaponReplaceProjectile
  - Interceptor.WeaponCumulativeDamage
  - Interceptor.KeepIntact
  - Interceptable
  - Interceptable.DeleteOnIntercept
  - Interceptable.WeaponOverride
  - ProjectileInterceptable
related:
  - type: key
    id: Interceptor.GuardRange.IsCylindrical
    scope: aircrafttype
  - type: key
    id: Interceptor.ApplyFirepowerMult
    scope: aircrafttype
---

An interceptor is an object that shoots at projectiles in flight. A techno type becomes one with the Phobos key [`Interceptor=yes`](/keys/interceptor/), and a projectile can be shot at when it is [`Interceptable=yes`](/keys/interceptable/), or when [`ProjectileInterceptable=yes`](/keys/projectileinterceptable/) in `[CombatDamage]` and it does not say. The keys follow the Phobos documentation's [Projectile interception logic](https://phobos.readthedocs.io/en/latest/New-or-Enhanced-Logics.html#projectile-interception-logic) section; this page describes what this engine does with them.

```ini title="rulesmd.ini"
[MyPointDefense] ; example BuildingType
Interceptor=yes
Interceptor.GuardRange=6
Interceptor.Weapon=0
Primary=MyFlakBurst

[MyMissile] ; example Projectile
Interceptable=yes
Armor=special_1
Strength=100
```

## Choosing a projectile

Every [`Interceptor.TargetingDelay`](/keys/interceptor.targetingdelay/) frames, an armed interceptor looks for a projectile, unless it has a target that is not a projectile, or a projectile target that no other interceptor's shot is already on the way to. A structure being built or sold does not look. The interceptor takes the first projectile, in the order the projectiles were made, that:

- is interceptable and is not a nuclear missile waiting to burst;
- is no farther than its [`Interceptor.GuardRange`](/keys/interceptor.guardrange/) for the object's rank and no nearer than its [`Interceptor.MinimumGuardRange`](/keys/interceptor.minimumguardrange/), measured in three dimensions unless [`Interceptor.GuardRange.IsCylindrical=yes`](/keys/interceptor.guardrange.iscylindrical/#scope-aircrafttype);
- has no `Armor` key, or an `Armor` against which the warhead of the [`Interceptor.Weapon`](/keys/interceptor.weapon/) is above 0%;
- was fired by a house [`Interceptor.CanTargetHouses`](/keys/interceptor.cantargethouses/) allows, a projectile without a house counting as an enemy's.

It prefers a projectile that no interceptor's shot is on the way to, and takes the first one that already has a shot coming only when there is no other. Only a projectile without an `Armor` key is marked this way; one with an `Armor` ranks with those not yet fired at. The chosen projectile becomes the object's target; a structure starts its attack at once. The weapon then has to reach it, so its own range limits the guard range.

An interceptor fires its `Interceptor.Weapon` at a projectile whatever its other weapon choices say. Once that shot leaves, other interceptors pass over the projectile unless it has an `Armor`, which may need more than one hit.

## Hitting a projectile

A shot fired at a projectile hits it where it bursts:

- A warhead without `CellSpread` hits only the projectile it was fired at, when it bursts within 32 leptons of it. An `Inviso=yes` shot bursts on the frame after it is fired and always hits.
- A warhead with `CellSpread` hits every interceptable projectile within that spread.

A hit shoots down a projectile without an `Armor` key at once. A projectile with an `Armor` loses the shot's damage times the warhead's `Verses` against that armor, with the fraction dropped, from its `Strength`, and is shot down when that reaches 0; a warhead with 0% against the armor does nothing to it. The shot's damage includes the firer's firepower bonuses unless [`Interceptor.ApplyFirepowerMult=no`](/keys/interceptor.applyfirepowermult/#scope-aircrafttype). With [`Interceptor.KeepIntact=yes`](/keys/interceptor.keepintact/), a hit never shoots the projectile down.

A shot down projectile ends on its next frame. It bursts where it is, with its own damage and warhead, unless [`Interceptor.DeleteOnIntercept`](/keys/interceptor.deleteonintercept/) on the interceptor, or else [`Interceptable.DeleteOnIntercept`](/keys/interceptable.deleteonintercept/) on the projectile, makes it vanish.

After any hit that its armor does not stop, a projectile takes on the [`Interceptor.WeaponOverride`](/keys/interceptor.weaponoverride/) weapon, or else its own [`Interceptable.WeaponOverride`](/keys/interceptable.weaponoverride/): it carries that weapon's `Damage`, or its own damage plus that `Damage` with [`Interceptor.WeaponCumulativeDamage=yes`](/keys/interceptor.weaponcumulativedamage/), and that weapon's `Warhead` and `Bright`. With [`Interceptor.WeaponReplaceProjectile=yes`](/keys/interceptor.weaponreplaceprojectile/) it also becomes that weapon's projectile at that weapon's `Speed`.
