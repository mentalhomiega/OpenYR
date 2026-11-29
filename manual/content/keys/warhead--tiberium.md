---
key: Warhead
scope: tiberium
label: Tiberium contact warhead
see_also: [TiberiumDamageEnabled, C4Warhead, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`[CombatDamage]` `C4Warhead`."
---

```ini title="rulesmd.ini"
[Riparius] ; a tiberium type
Warhead=TibBurnWH
```

With Ares [`TiberiumDamageEnabled=yes`](/keys/tiberiumdamageenabled/), the hit an object takes on entering a cell of this tiberium uses this warhead, so its `Verses` set how much each armor takes. It does not change the warhead of the tiberium's chain reaction, which [`ExplosionWarhead`](/keys/explosionwarhead/) sets.
