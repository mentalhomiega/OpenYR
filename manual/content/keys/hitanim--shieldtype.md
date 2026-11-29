---
key: HitAnim
scope: shieldtype
summary: "Animations, one picked at random, played when a hit damages the shield without breaking it."
see_also: ["system:shields", "Shield.HitAnim"]
when_omitted:
  kind: value
  value: "none"
---

A hit that damages the shield and leaves it up plays a random one of these animations at the object's centre. A warhead's [`Shield.HitAnim`](/keys/shield.hitanim/) replaces the list, and [`Shield.SkipHitAnim=yes`](/keys/shield.skiphitanim/) plays none. See [What a hit shows](/systems/shields/#what-a-hit-shows).
