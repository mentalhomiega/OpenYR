---
key: Interceptor.TargetingDelay
scope: aircrafttype
summary: "The frames between an interceptor's looks for a projectile to shoot at."
see_also: ["system:interception"]
when_omitted:
  kind: value
  value: "1"
---

An interceptor looks for a projectile once every this many frames, on a frame set by the object's number so that interceptors do not all look on the same frame. A value below 1 is logged and taken as 1. See [Choosing a projectile](/systems/interception/#choosing-a-projectile).
