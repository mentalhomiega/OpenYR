---
key: BuildingTypeSelectable
summary: "With yes, the type-select key selects structures of the selected types too."
see_also: [UndeploysInto]
when_omitted:
  kind: value
  value: "no"
---

`BuildingTypeSelectable` is a Phobos key in `[General]`. The type-select key normally leaves structures out, except those with [`UndeploysInto`](/keys/undeploysinto/) set, as in Yuri's Revenge; holding the key and clicking a structure selects every structure of its type either way. With `yes`, a tap of the key also selects the player's other structures of the selected types, first on screen and then across the map.

```ini title="rulesmd.ini"
[General]
BuildingTypeSelectable=yes
```
