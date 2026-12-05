---
key: Shield.Penetrate.Types
scope: warheadtype
summary: "The shield types this warhead goes through; empty for those Shield.AffectTypes lists."
see_also: ["system:shields", "Shield.Penetrate", "Shield.AffectTypes"]
when_omitted:
  kind: inherited
  note: "Shield.AffectTypes, and every shield type when that is empty too."
---

A [`Shield.Penetrate=yes`](/keys/shield.penetrate/) or `Psychedelic=yes` warhead goes only through the shield types listed here. See [Taking hits](/systems/shields/#taking-hits).
