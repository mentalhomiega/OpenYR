---
key: CloakVisible
scope: lasertrailtype
summary: "With yes, a cloaked object still draws this trail."
see_also: ["system:laser-trails", "CloakVisible.DetectedOnly"]
when_omitted:
  kind: value
  value: "no"
---

A cloaked object draws none of its trails unless their type is `CloakVisible=yes`; [`CloakVisible.DetectedOnly`](/keys/cloakvisible.detectedonly/) limits who sees it. A projectile's trail is always drawn. See [Laser trails](/systems/laser-trails/#cloaked-objects).
