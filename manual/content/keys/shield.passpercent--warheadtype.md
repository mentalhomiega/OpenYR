---
key: Shield.PassPercent
scope: warheadtype
summary: "The PassPercent this warhead's hits use, in place of the shield type's."
see_also: ["system:shields", "PassPercent"]
when_omitted:
  kind: inherited
  note: "The hit shield type's PassPercent."
---

Replaces the [`PassPercent`](/keys/passpercent/) of the shield types [`Shield.AffectTypes`](/keys/shield.affecttypes/) allows, for this warhead's hits: `1.0` puts the whole hit on the object as well as on the shield. See [Taking hits](/systems/shields/#taking-hits).
