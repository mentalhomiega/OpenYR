---
key: Shield.AffectTypes
scope: warheadtype
summary: "The shield types the warhead's Shield keys apply to; empty for every type."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "none"
---

[`Shield.AbsorbPercent`](/keys/shield.absorbpercent/) and [`Shield.PassPercent`](/keys/shield.passpercent/) apply only to the shield types listed here, and the list stands in for an empty [`Shield.Penetrate.Types`](/keys/shield.penetrate.types/) or [`Shield.Break.Types`](/keys/shield.break.types/). An empty list affects every shield type. See [Taking hits](/systems/shields/#taking-hits).
