---
key: ExtraWarheads.FullDetonation
summary: "Whether each of this weapon's ExtraWarheads goes off fully, with its animation, or deals only its blast damage."
see_also: [ExtraWarheads]
when_omitted:
  kind: value
  value: "yes for every warhead"
---

`ExtraWarheads.FullDetonation` is a Phobos key: a comma-separated list of `yes` and `no`, one for each entry of [`ExtraWarheads`](/keys/extrawarheads/). A warhead beyond the end of the list takes the last value.

With `yes`, the warhead goes off as the burst of the rules' `Invisible` projectile, so it shows its animation, light, debris and splash, as a projectile of its own would. With `no`, or when the rules have no `Invisible` projectile, it deals only its blast damage and the side effects of its keys.
