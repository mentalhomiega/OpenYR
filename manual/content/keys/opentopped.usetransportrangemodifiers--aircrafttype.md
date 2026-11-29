---
key: OpenTopped.UseTransportRangeModifiers
scope: aircrafttype
summary: "With yes, passengers firing out of this open-topped transport take its attached effects’ weapon range modifiers."
see_also: ["OpenTopped", "system:attached-effect-types"]
when_omitted:
  kind: value
  value: "the [General] value"
---

A passenger that fires out of this transport uses the weapon range modifiers (`WeaponRange.Multiplier` and `WeaponRange.ExtraRange`) of the transport’s active attached effects in place of its own. Set it on an [`OpenTopped=yes`](/keys/opentopped/) transport. See [Attached effect types](/systems/attached-effect-types/#open-topped-transports).
