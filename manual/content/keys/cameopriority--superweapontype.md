---
key: CameoPriority
scope: superweapontype
summary: "A greater value puts this superweapon's cameo ahead of the others on its strip, before every other ordering rule."
see_also: [CameoSortOrder, SortCameoByName, "system:sidebar"]
when_omitted:
  kind: value
  value: "0"
---

`CameoPriority` is a Phobos key. In the usual sidebar order, the cameo with the greater value goes first, whatever the other rules in [the order of the strips](/systems/sidebar/#the-order-of-the-strips) say; cameos with the same value are ordered by those rules. Negative values are allowed. [`UseCameoSortOrder=yes`](/keys/usecameosortorder/) replaces the whole order and ignores this key.

```ini title="rulesmd.ini"
[MyNukeSpecial] ; example SuperWeaponType
CameoPriority=5
```
