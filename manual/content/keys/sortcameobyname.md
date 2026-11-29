---
key: SortCameoByName
summary: "With yes, cameos that tie on every other sidebar rule are ordered by their type IDs before the names shown."
see_also: [CameoPriority, "system:sidebar"]
when_omitted:
  kind: value
  value: "no"
---

`SortCameoByName` is a Phobos key in `[General]`. The last rule of [the order of the strips](/systems/sidebar/#the-order-of-the-strips) compares the names the player sees, which change with the language of the string table. With `yes`, the section names of the two types are compared first, so the order stays the same in every language.

```ini title="rulesmd.ini"
[General]
SortCameoByName=yes
```
