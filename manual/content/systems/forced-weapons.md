---
title: Forced weapon choices
summary: "Phobos ForceWeapon keys that make an object use a set weapon against cloaked, disguised or stunned targets, targets within set distances, or targets of a kind."
category: combat-targeting
keys:
  - ForceWeapon.Naval.Decloaked
  - ForceWeapon.Cloaked
  - ForceWeapon.Disguised
  - ForceWeapon.UnderEMP
  - ForceWeapon.InRange
  - ForceWeapon.InRange.Overrides
  - ForceAAWeapon.InRange
  - ForceAAWeapon.InRange.Overrides
  - ForceWeapon.Buildings
  - ForceWeapon.Defenses
  - ForceWeapon.Infantry
  - ForceWeapon.Naval.Units
  - ForceWeapon.Units
  - ForceWeapon.Aircraft
  - ForceAAWeapon.Infantry
  - ForceAAWeapon.Units
  - ForceAAWeapon.Aircraft
related:
  - type: key
    id: ForceWeapon.InRange.ApplyRangeModifiers
    scope: aircrafttype
  - type: key
    id: ForceWeapon.InRange.TechnoOnly
    scope: aircrafttype
  - type: key
    id: ForceAAWeapon.InRange.ApplyRangeModifiers
    scope: aircrafttype
  - type: system
    id: target-selection
---

The Phobos `ForceWeapon` and `ForceAAWeapon` keys on an infantry, vehicle, aircraft or structure type name the weapon an object of that type uses against some targets, in place of the [usual choice](/systems/target-selection/#which-weapon-the-score-assumes). The keys follow the Phobos documentation's [Forcing specific weapon against certain targets](https://phobos.readthedocs.io/en/latest/New-or-Enhanced-Logics.html#forcing-specific-weapon-against-certain-targets) section; this page describes what this engine does with them.

```ini title="rulesmd.ini"
[MyTank] ; example VehicleType
Primary=MyCannon
Secondary=MyMachineGun
ForceWeapon.Infantry=1
ForceWeapon.Cloaked=0
```

Each key takes a weapon number: 0 for the primary, 1 for the secondary, or the number of a `WeaponN` weapon. -1, the default, forces nothing, and a number with no weapon slot is ignored.

## When the keys apply

The keys apply wherever the object picks a weapon for a target: when it scores possible targets, checks its range, and fires. They apply only to an object whose type has both a primary and a secondary weapon, with a secondary that is not [`NeverUse=yes`](/keys/neveruse/). These choices come first and are not changed:

- every choice of a `DeployFire=yes` soldier, and the deploy weapon of a deployed `DeployFire=yes` vehicle;
- the `NoAmmoWeapon` of an object low on ammunition;
- an `AreaFire=yes` weapon aimed at the object's own cell;
- the turret weapon of a type with several turrets that is not `IsGattling=yes`;
- an [interceptor's](/systems/interception/) weapon against a projectile.

A forced weapon replaces the choice for the range and target checks too. When it cannot reach or harm the target, the object does not switch to its other weapon.

The tests below run in order, and the first that forces a weapon decides. A test that forces nothing passes the target to the next.

## Target states

Against an infantry, vehicle, aircraft or structure, these keys are tested in this order:

| Key | The target |
| --- | --- |
| [`ForceWeapon.Naval.Decloaked`](/keys/forceweapon.naval.decloaked/) | has a type with `Cloakable=yes` and `Naval=yes`, and is fully uncloaked |
| [`ForceWeapon.Cloaked`](/keys/forceweapon.cloaked/) | is fully cloaked |
| [`ForceWeapon.Disguised`](/keys/forceweapon.disguised/) | wears a disguise or has a `MirageType` |
| [`ForceWeapon.UnderEMP`](/keys/forceweapon.underemp/) | is disabled by an EMP |

## Distance lists

[`ForceWeapon.InRange`](/keys/forceweapon.inrange/) lists weapon numbers, and [`ForceWeapon.InRange.Overrides`](/keys/forceweapon.inrange.overrides/) lists a distance in cells for each entry at the same place. The object uses the weapon of the first entry whose distance is at least the distance to the target, measured between centres and including height. An entry of -1 that is reached first keeps the usual choice from these lists, and the target-kind tests still follow.

Against a target in the air, [`ForceAAWeapon.InRange`](/keys/forceaaweapon.inrange/) and [`ForceAAWeapon.InRange.Overrides`](/keys/forceaaweapon.inrange.overrides/) replace the two lists when `ForceAAWeapon.InRange` has entries.

An entry's distance is its override when that is above 0. Otherwise it is the weapon's `Range` with [`ForceWeapon.InRange.ApplyRangeModifiers=yes`](/keys/forceweapon.inrange.applyrangemodifiers/#scope-aircrafttype), or [`ForceAAWeapon.InRange.ApplyRangeModifiers=yes`](/keys/forceaaweapon.inrange.applyrangemodifiers/#scope-aircrafttype) for the air list, and 0 without it. Set an override for every entry or turn on `ApplyRangeModifiers`; an entry with a distance of 0 only reaches a target at the object's own centre. With `ApplyRangeModifiers=yes`, every distance also takes the [`WeaponRange.Multiplier`](/keys/weaponrange.multiplier/) and [`WeaponRange.ExtraRange`](/keys/weaponrange.extrarange/) of the object's [attached effects](/systems/attached-effect-types/) that apply to the entry's weapon. A -1 entry measures with the weapon of the usual choice.

The lists are tested only against an infantry, vehicle, aircraft or structure, unless [`ForceWeapon.InRange.TechnoOnly=no`](/keys/forceweapon.inrange.technoonly/#scope-aircrafttype) also lets them apply to a cell or any other target. The three switches take their `[General]` keys of the same name when a type does not set them.

## Target kinds

The last tests pick a weapon by what the target is:

| Target | Key | Replaced by, when set |
| --- | --- | --- |
| A structure | [`ForceWeapon.Buildings`](/keys/forceweapon.buildings/) | [`ForceWeapon.Defenses`](/keys/forceweapon.defenses/) for a `BuildCat=Combat` structure |
| A soldier | [`ForceWeapon.Infantry`](/keys/forceweapon.infantry/) | [`ForceAAWeapon.Infantry`](/keys/forceaaweapon.infantry/) in the air |
| A vehicle | [`ForceWeapon.Units`](/keys/forceweapon.units/) | [`ForceWeapon.Naval.Units`](/keys/forceweapon.naval.units/) for a `Naval=yes` vehicle; [`ForceAAWeapon.Units`](/keys/forceaaweapon.units/) in the air, before both |
| An aircraft | [`ForceWeapon.Aircraft`](/keys/forceweapon.aircraft/) | [`ForceAAWeapon.Aircraft`](/keys/forceaaweapon.aircraft/) in the air |

## Differences from Phobos

- Without an override or `ApplyRangeModifiers=yes`, a distance list entry's distance is 0, as in the Phobos source. The Phobos documentation gives the weapon's range instead.
- `ApplyRangeModifiers=yes` applies the range changes of attached effects only. This engine reads no other range bonus that Phobos applies there.
