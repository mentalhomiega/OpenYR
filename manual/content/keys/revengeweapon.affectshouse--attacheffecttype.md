---
key: RevengeWeapon.AffectsHouse
scope: attacheffecttype
summary: "The houses whose objects set off the effect's RevengeWeapon, judged from the house the weapon belongs to."
see_also: ["system:attached-effect-types", "RevengeWeapon.AffectsHouses"]
when_omitted:
  kind: value
  value: "all"
---

The weapon belongs to the object's owner, or with [`RevengeWeapon.UseInvokerAsOwner`](/keys/revengeweapon.useinvokerasowner/) to the invoker's. Takes the values of other Phobos `AffectsHouse` keys, such as `owner`, `allies` and `enemies`. See [Revenge weapons](/systems/attached-effect-types/#revenge-weapons).
