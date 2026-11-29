---
key: RevengeWeapon.UseInvokerAsOwner
summary: "With yes, the effect's RevengeWeapon belongs to the effect's invoker instead of the object."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "no"
---

When the invoker is gone, or [`RevengeWeapon.AffectsHouse`](/keys/revengeweapon.affectshouse/#scope-attacheffecttype) refuses its owner, the weapon goes off for the invoker's house without a firer, if `AffectsHouse` allows that house. See [Revenge weapons](/systems/attached-effect-types/#revenge-weapons).
