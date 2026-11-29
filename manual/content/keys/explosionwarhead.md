---
key: ExplosionWarhead
summary: "The warhead of a tiberium chain reaction's blast in a cell of this tiberium."
see_also: [ExplosionDamage, C4Warhead, TiberiumChainReaction, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`[CombatDamage]` `C4Warhead`."
---

`ExplosionWarhead` is an Ares key for a tiberium type in `[Tiberiums]`. The blast that an animation with [`TiberiumChainReaction=yes`](/keys/tiberiumchainreaction/) sets off in a cell of this tiberium uses this warhead, in place of [`C4Warhead`](/keys/c4warhead/). The Red Alert 2 `C4Warhead` has no spread, so the stock blast hurts only what stands in the cell; a warhead with a [`CellSpread`](/keys/cellspread/) reaches further.

```ini title="rulesmd.ini"
[Cruentus] ; a tiberium type
ExplosionWarhead=GemBlastWH
```
