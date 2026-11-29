---
key: Shield.Penetrate
scope: warheadtype
summary: "With yes, the warhead goes through shields to the object behind them."
see_also: ["system:shields", "Shield.Penetrate.Types"]
when_omitted:
  kind: value
  value: "no"
---

A `Shield.Penetrate=yes` warhead hits a shielded object as if it had no shield, and an attacker judges it against the object's own armor. [`Shield.Penetrate.Types`](/keys/shield.penetrate.types/) limits it to some shield types. See [Taking hits](/systems/shields/#taking-hits).
