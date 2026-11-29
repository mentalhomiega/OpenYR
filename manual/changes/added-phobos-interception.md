---
title: Add Phobos projectile interception
category: feature
release: 0.2.0
targets:
- type: key
  id: Interceptable
  effect: added
- type: key
  id: Interceptable.DeleteOnIntercept
  effect: added
- type: key
  id: Interceptable.WeaponOverride
  effect: added
- type: key
  id: Interceptor
  effect: added
- type: key
  id: Interceptor.ApplyFirepowerMult
  effect: added
- type: key
  id: Interceptor.CanTargetHouses
  effect: added
- type: key
  id: Interceptor.DeleteOnIntercept
  effect: added
- type: key
  id: Interceptor.EliteGuardRange
  effect: added
- type: key
  id: Interceptor.EliteMinimumGuardRange
  effect: added
- type: key
  id: Interceptor.GuardRange
  effect: added
- type: key
  id: Interceptor.GuardRange.IsCylindrical
  effect: added
- type: key
  id: Interceptor.KeepIntact
  effect: added
- type: key
  id: Interceptor.MinimumGuardRange
  effect: added
- type: key
  id: Interceptor.RookieGuardRange
  effect: added
- type: key
  id: Interceptor.RookieMinimumGuardRange
  effect: added
- type: key
  id: Interceptor.TargetingDelay
  effect: added
- type: key
  id: Interceptor.VeteranGuardRange
  effect: added
- type: key
  id: Interceptor.VeteranMinimumGuardRange
  effect: added
- type: key
  id: Interceptor.Weapon
  effect: added
- type: key
  id: Interceptor.WeaponCumulativeDamage
  effect: added
- type: key
  id: Interceptor.WeaponOverride
  effect: added
- type: key
  id: Interceptor.WeaponReplaceProjectile
  effect: added
- type: key
  id: ProjectileInterceptable
  effect: added
credit: [MentalHomiega]
---

Objects can now shoot down projectiles in flight with the Phobos `Interceptor` keys, and projectiles can be made targets with `Interceptable` and its keys. [Projectile interception](/systems/interception/) lists what is supported. Objects and projectiles without the keys work as before.
