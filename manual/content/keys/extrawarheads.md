---
key: ExtraWarheads
summary: "Warheads that go off after this weapon's own, where its projectile bursts."
see_also: [ExtraWarheads.DamageOverrides, ExtraWarheads.DetonationChances, ExtraWarheads.FullDetonation, ExtraWarheads.RollChances]
when_omitted:
  kind: value
  value: "none"
---

`ExtraWarheads` is a Phobos key. It lists warheads that go off, in the listed order, each time a projectile fired by this weapon bursts, at the same point and after the weapon's own [`Warhead`](/keys/warhead/). The bomblets of a [`Splits=yes`](/keys/splits/) projectile set off no list, since no weapon fires them; the shots of an [`AirburstWeapon`](/keys/airburstweapon/) that bursts over cells set off that weapon's list. List each warhead in `[Warheads]` as well.

Each extra warhead deals the weapon's `Damage`, or its entry in [`ExtraWarheads.DamageOverrides`](/keys/extrawarheads.damageoverrides/), goes off on its chance in [`ExtraWarheads.DetonationChances`](/keys/extrawarheads.detonationchances/), and is a full detonation unless [`ExtraWarheads.FullDetonation`](/keys/extrawarheads.fulldetonation/) says no. [`ExtraWarheads.RollChances`](/keys/extrawarheads.rollchances/) turns the list into random picks instead.

```ini title="rulesmd.ini"
[MyFlameShell] ; example WeaponType
Warhead=HE
ExtraWarheads=Fire,EMPWH
ExtraWarheads.DamageOverrides=30,1
```
