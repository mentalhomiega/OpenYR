---
key: IsHouseColor
scope: lasertrailtype
label: Laser trail in house colour
see_also: ["system:laser-trails"]
when_omitted:
  kind: value
  value: "no"
---

With `yes`, the trail is drawn in the house laser colour of the object's owner, or of the house that fired the projectile, in place of [`Color`](/keys/color/#scope-lasertrailtype). A projectile with no firing house keeps `Color`. See [Laser trails](/systems/laser-trails/#how-a-trail-is-drawn).
