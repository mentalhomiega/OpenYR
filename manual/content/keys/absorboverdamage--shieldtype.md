---
key: AbsorbOverDamage
scope: shieldtype
summary: "With yes, a hit that breaks the shield passes nothing left over to the object."
see_also: ["system:shields", "PassPercent"]
when_omitted:
  kind: value
  value: "no"
---

When a hit breaks the shield, the damage the shield could not take normally goes on to the object. With `AbsorbOverDamage=yes` it does not; the object takes only its [`PassPercent`](/keys/passpercent/) share. See [Taking hits](/systems/shields/#taking-hits).
