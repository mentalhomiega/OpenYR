---
key: Refinery.UseStorage
summary: "With yes, ore unloaded at this refinery goes into its owner's storage buildings instead of the bank."
see_also: [Refinery, Storage, Message.SilosNeeded, "system:tiberium"]
when_omitted:
  kind: value
  value: "no"
---

`Refinery.UseStorage` is an Ares key. With `yes`, each unit of ore or gems a harvester unloads at this structure is stored in its owner's buildings with [`Storage`](/keys/storage/) and becomes credits only when the house spends it, as [Credits and storage](/systems/tiberium/#credits-and-storage) describes. Units that find no free storage are lost. The ore purifier bonus is still paid to the bank. With `no`, the units are paid out at once.

The key also lets a refinery with `PipScale=Tiberium` show its stored units as pips under Ares rules, as [`PipScale`](/keys/pipscale/) describes.

```ini title="rulesmd.ini"
[GAREFN] ; example BuildingType
Refinery.UseStorage=yes
Storage=1000
```
