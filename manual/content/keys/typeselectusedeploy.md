---
key: TypeSelectUseDeploy
summary: "Under Ares rules, whether type select also picks the deployed or undeployed form of a selected type."
see_also: [GroupAs, DeploysInto, UndeploysInto]
when_omitted:
  kind: value
  value: "yes"
---

`TypeSelectUseDeploy` goes in `[General]` and applies when the rules declare [`[ArmorTypes]`](/systems/armor-types/). With `yes`, the type select command picks, besides every object grouped with a selected object's type, every object grouped with that type's [`DeploysInto`](/keys/deploysinto/) or [`UndeploysInto`](/keys/undeploysinto/) type, so a Slave Miner and a deployed Slave Miner are selected together. With `no` they are told apart; give them one [`GroupAs`](/keys/groupas/) name to keep them together. Rules without `[ArmorTypes]` select by group alone. An Ares key.

```ini title="rulesmd.ini"
[General]
TypeSelectUseDeploy=no
```
