---
key: Interceptor.CanTargetHouses
scope: aircrafttype
summary: "Whose projectiles the interceptor shoots at, judged by the house that fired them."
see_also: ["system:interception"]
when_omitted:
  kind: value
  value: "enemies"
---

Takes the Phobos house names: `owner` or `self`, `allies` or `ally`, `enemies` or `enemy`, `neutral`, `team`, `others`, `all` and `none`, which can be combined with commas. A projectile without a firing house counts as an enemy's. See [Choosing a projectile](/systems/interception/#choosing-a-projectile).
