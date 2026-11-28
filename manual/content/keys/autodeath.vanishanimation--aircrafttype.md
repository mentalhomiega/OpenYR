---
key: AutoDeath.VanishAnimation
scope: aircrafttype
summary: "The animations, one picked at random, that play where an object vanishes."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "none"
---

`AutoDeath.VanishAnimation` is a Phobos key. It lists animations; when [`AutoDeath.Behavior=vanish`](/keys/autodeath.behavior/) removes an object on the map, one of them, picked at random, plays at the object's centre and belongs to the object's owner. With one animation no random number is drawn. A passenger removed from its transport plays none.
