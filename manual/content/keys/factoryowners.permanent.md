---
key: FactoryOwners.Permanent
summary: "Lets a house that captures this structure keep its first owner's plans for good."
see_also: [FactoryOwners, FactoryOwners.Forbidden]
when_omitted:
  kind: value
  value: "no"
---

`FactoryOwners.Permanent` is an Ares key for a structure type. With yes, a house that captures a structure of this type keeps the plans of the country that first owned it: for [`FactoryOwners`](/keys/factoryowners/) and [`FactoryOwners.Forbidden`](/keys/factoryowners.forbidden/), the house counts that country as if it still had a factory of it, even after the structure is sold, destroyed or lost.

```ini title="rulesmd.ini"
[GAWEAP] ; a BuildingType
FactoryOwners.Permanent=yes
```
