---
key: Pips.HideIfNoStrength
scope: shieldtype
summary: "With yes, the strength bar is not drawn while the shield is down."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "no"
---

A shield that is down and has no [`Respawn`](/keys/respawn/) never shows its bar. With `Pips.HideIfNoStrength=yes` a shield that will come back hides its bar too until it does. See [Strength bar](/systems/shields/#strength-bar).
