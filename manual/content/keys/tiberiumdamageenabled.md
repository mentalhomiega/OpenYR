---
key: TiberiumDamageEnabled
summary: "Hurts objects that are not tiberium-proof when they enter a tiberium cell."
see_also: [TiberiumProof, TiberiumTransmogrify, "system:tiberium"]
when_omitted:
  kind: value
  value: "no"
---

`TiberiumDamageEnabled` in `[General]` is an Ares key. With yes, an infantryman, vehicle or aircraft takes one hit each time it reaches the centre of a tiberium cell, however long it then stays. The hit carries the tiberium type's [`Damage`](/keys/damage/#scope-tiberium) through its [`Warhead`](/keys/warhead/#scope-tiberium), with no attacker, so armor applies.

These objects take no hit:

- one whose type is [`TiberiumProof=yes`](/keys/tiberiumproof/), which is the default for all but infantry, or one with the `TIBERIUM_PROOF` veteran ability;
- one on a bridge over the cell, or more than [`HoverHeight`](/keys/hoverheight/) above the ground.

An object the hit kills comes back as a neutral [`SmallVisceroid`](/keys/smallvisceroid/#scope-global-rules) at the [`TiberiumTransmogrify`](/keys/tiberiumtransmogrify/) chance, when the map sets `TiberiumDeathToVisceroid=yes` in `[Basic]`.

```ini title="rulesmd.ini"
[General]
TiberiumDamageEnabled=yes
```
