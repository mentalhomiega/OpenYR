---
key: CloakVisible.DetectedOnly
scope: lasertrailtype
summary: "With yes, a CloakVisible trail on a cloaked enemy shows only where the player's sensors reach."
see_also: ["system:laser-trails", "CloakVisible"]
when_omitted:
  kind: value
  value: "no"
---

With [`CloakVisible=yes`](/keys/cloakvisible/) and `CloakVisible.DetectedOnly=yes`, a cloaked object's trail is drawn for its owner, its allies and observers, and for any other player only while the object stands in a cell that player's sensors cover. See [Laser trails](/systems/laser-trails/#cloaked-objects).
