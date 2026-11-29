---
key: CumulativeAnimations
scope: attacheffecttype
summary: "The animations of a cumulative effect, chosen by the number of active instances."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

Used instead of [`Animation`](/keys/animation/) for a type with `Cumulative=yes`. One animation shows for all instances, held by the instance with the most time left, and passes to another instance when that one ends. The first entry shows for one instance, the next for two, and the last serves for more; [`CumulativeAnimations.CountIncrement`](/keys/cumulativeanimations.countincrement/) changes the step. See [Animation](/systems/attached-effect-types/#animation).
