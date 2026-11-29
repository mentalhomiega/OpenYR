---
key: Tint.VisibleToHouses
scope: shieldtype
label: Shield tint viewers
summary: "The houses, seen from the local player, whose objects show the tint."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "all"
---

A list of `owner` (or `self`), `allies`, `team` (owner and allies), `enemies`, `neutral`, `others`, `all` and `none`. The tint shows only when the local player's relation to the object's owner is in the list. It changes the picture and nothing the game counts. See [Tint](/systems/shields/#tint).
