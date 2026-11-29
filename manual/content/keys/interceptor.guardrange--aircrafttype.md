---
key: Interceptor.GuardRange
scope: aircrafttype
summary: "The farthest, in cells, an interceptor shoots at a projectile."
see_also: ["system:interception", "Interceptor.MinimumGuardRange"]
when_omitted:
  kind: value
  value: "0"
---

The farthest a projectile can be, in cells, for an interceptor to shoot at it. It sets the range of every rank, and `Interceptor.RookieGuardRange`, `.VeteranGuardRange` and `.EliteGuardRange` then set one rank each. The weapon's own range still has to reach it. See [Choosing a projectile](/systems/interception/#choosing-a-projectile).
