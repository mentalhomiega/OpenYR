---
key: AttachEffect.RemoveTypes
scope: weapontype
summary: "Phobos attached effect types the weapon removes from the object."
see_also: ["system:attached-effect-types", "AttachEffect.RemoveGroups", "AttachEffect.CumulativeRemoveMinCounts", "AttachEffect.CumulativeRemoveMaxCounts"]
when_omitted:
  kind: value
  value: "none"
---

Removal comes after the weapon attaches its own effects, and fires each removed effect's `ExpireWeapon` for `remove`. See [Removing](/systems/attached-effect-types/#removing).
