---
key: DiscardOn
summary: "Conditions that end the attached effect early."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

A comma-separated list of `entry`, `move`, `stationary`, `firing`, `receiveddamage`, `selling`, `undeploying`, `invokerdie`, `ammo`, `health` and `ownerchange`, or `none`. A discarded effect fires its `ExpireWeapon` for `discard`. The Phobos names `drain`, `inrange`, `outofrange`, `harvesting`, `mission`, `landtype` and `sequence` are accepted and never discard. [Discard conditions](/systems/attached-effect-types/#discard-conditions) describes each condition.
