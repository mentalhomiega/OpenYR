---
key: RevengeWeapon
scope: aircrafttype
summary: "A weapon set off on the object that destroys an object of this type."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

The weapon goes off at the destroyer's centre, aimed at it, with its own `Damage`, for the destroyed object and its owner. It needs a destroying object that is still in the game, and an owner that [`RevengeWeapon.AffectsHouse`](/keys/revengeweapon.affectshouse/#scope-aircrafttype) allows. A warhead's [`SuppressRevengeWeapons`](/keys/suppressrevengeweapons/) can stop it. See [Revenge weapons](/systems/attached-effect-types/#revenge-weapons).
