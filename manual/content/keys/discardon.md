---
key: DiscardOn
summary: "Conditions that end the attached effect early."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

A comma-separated list of `entry`, `move`, `stationary`, `drain`, `inrange`, `outofrange`, `firing`, `receiveddamage`, `selling`, `undeploying`, `harvesting`, `invokerdie`, `ammo`, `health`, `mission`, `landtype`, `sequence` and `ownerchange`, or `none`. A discarded effect fires its `ExpireWeapon` for `discard`. [Discard conditions](/systems/attached-effect-types/#discard-conditions) describes each condition.
