---
key: Interceptable.DeleteOnIntercept
scope: bullettype
summary: "With yes, the projectile vanishes without bursting when it is shot down."
see_also: ["system:interception"]
when_omitted:
  kind: value
  value: "no"
---

A shot down projectile normally bursts where it is, with its own damage and warhead. With `yes` it vanishes. The interceptor's [`Interceptor.DeleteOnIntercept`](/keys/interceptor.deleteonintercept/) decides instead when it sets it. See [Hitting a projectile](/systems/interception/#hitting-a-projectile).
