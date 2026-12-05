---
key: Interceptor.DeleteOnIntercept
scope: aircrafttype
summary: "With yes, a projectile this interceptor shoots down vanishes without bursting."
see_also: ["system:interception"]
when_omitted:
  kind: inherited
  note: "The projectile's Interceptable.DeleteOnIntercept."
---

Decides for this interceptor's hits whether a shot down projectile vanishes (`yes`) or bursts where it is (`no`), in place of the projectile's [`Interceptable.DeleteOnIntercept`](/keys/interceptable.deleteonintercept/). See [Hitting a projectile](/systems/interception/#hitting-a-projectile).
