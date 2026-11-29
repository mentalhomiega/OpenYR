---
key: AllowTransfer.Convert
scope: shieldtype
label: Shield moves on conversion
summary: "Whether the shield stays with its object when an Ares conversion changes the object’s type."
see_also: ["system:shields", "AllowTransfer"]
when_omitted:
  kind: inherited
  note: "AllowTransfer."
---

Works as [`AllowTransfer`](/keys/allowtransfer/#scope-shieldtype) does for a conversion that leaves the object in place; deploying and undeploying follow `AllowTransfer`. See [Changing type](/systems/shields/#changing-type).
