---
key: ExpireWeapon.CumulativeOnlyOnce
summary: "With yes, a cumulative effect fires its ExpireWeapon once for all its instances."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "no"
---

On death the weapon fires once. On `expire` and `remove` it fires only when no other instance is still working, and on `discard` not at all while the discarded instance works. See [Expire weapons](/systems/attached-effect-types/#expire-weapons).
