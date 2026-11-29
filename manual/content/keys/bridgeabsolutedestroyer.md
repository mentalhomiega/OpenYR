---
key: BridgeAbsoluteDestroyer
summary: "With yes, this warhead damages a bridge without the BridgeStrength roll."
see_also: [IonCannonWarhead, BridgeStrength, Wall]
when_omitted:
  kind: computed
  note: "yes for the warhead `[CombatDamage]` `IonCannonWarhead` names, no for every other."
---

`BridgeAbsoluteDestroyer` is an Ares key. A blast of a `BridgeAbsoluteDestroyer=yes` warhead damages every bridge piece it reaches without the [`BridgeStrength`](/keys/bridgestrength/) roll, and on a high bridge span it keeps damaging the cell, up to four times, until the piece falls. The warhead also needs [`Wall=yes`](/keys/wall/#scope-warheadtype) to touch a high bridge. Without the key, only the [`IonCannonWarhead`](/keys/ioncannonwarhead/) behaves this way, as in Yuri's Revenge; `BridgeAbsoluteDestroyer=no` on that warhead makes it roll like any other.

```ini title="rulesmd.ini"
[MyBridgeBusterWH] ; example WarheadType
Wall=yes
BridgeAbsoluteDestroyer=yes
```
