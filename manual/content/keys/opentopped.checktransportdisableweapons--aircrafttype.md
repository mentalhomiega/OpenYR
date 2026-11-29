---
key: OpenTopped.CheckTransportDisableWeapons
scope: aircrafttype
summary: "With yes, passengers firing out of this open-topped transport hold fire while its weapons are disabled."
see_also: ["OpenTopped", "system:attached-effect-types"]
when_omitted:
  kind: value
  value: "the [General] value"
---

A passenger that fires out of this transport holds fire while an active `DisableWeapons=yes` effect holds the transport’s own weapons. Set it on an [`OpenTopped=yes`](/keys/opentopped/) transport. See [Attached effect types](/systems/attached-effect-types/#open-topped-transports).
