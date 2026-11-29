---
key: HitFlash
scope: shieldtype
summary: "With yes, a hit that damages the shield without breaking it makes a light flash."
see_also: ["system:shields", "HitFlash.FixedSize", "HitFlash.Red", "HitFlash.Green", "HitFlash.Blue", "HitFlash.Black"]
when_omitted:
  kind: value
  value: "no"
---

With `HitFlash=yes`, a hit that damages the shield and leaves it up makes a light flash at the object, as large as one for twice the shield's damage, unless the warhead is [`Shield.HitFlash=no`](/keys/shield.hitflash/). [`HitFlash.FixedSize`](/keys/hitflash.fixedsize/) fixes the size and the colour keys change the colour. See [What a hit shows](/systems/shields/#what-a-hit-shows).
