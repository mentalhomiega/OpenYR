---
key: Respawn
scope: shieldtype
summary: "The strength a broken shield comes back with: a share of its Strength, or a number of points."
see_also: ["system:shields", "Respawn.Rate"]
when_omitted:
  kind: value
  value: "0.0"
---

A broken shield comes back after [`Respawn.Rate`](/keys/respawn.rate/) with the strength `Respawn` gives. A value from -1 to 1, such as `50%`, is that share of the full strength, rounded to the nearest point; any other value is a number of points. 0 keeps a broken shield down for good. See [Recovering](/systems/shields/#recovering).
