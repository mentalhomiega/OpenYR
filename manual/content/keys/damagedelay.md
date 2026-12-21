---
key: DamageDelay
summary: Minutes between the damage ticks of Ares low-power structure wear.
see_also: ["Degrade.Enabled", "system:low-power-degrade"]
when_omitted:
  kind: value
  value: "1"
---

`DamageDelay` in `[General]` sets how often [low-power structure wear](/systems/low-power-degrade/) damages the structures of a house short of [power](/systems/power/). Without [`Degrade.Enabled=yes`](/keys/degrade.enabled/) it has no effect: a house short of power takes no damage to its structures, whatever this value is.
