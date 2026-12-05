---
key: SecretLab.RequiredHouses
summary: The countries a tech secret lab may give this type to, under Ares rules.
see_also: [SecretLab, SecretLab.PossibleBoons, "system:production"]
when_omitted:
  kind: inherited
  note: "Every country."
---

`SecretLab.RequiredHouses` lists countries by name, as `RequiredHouses=` does. It applies when the rules declare [`[ArmorTypes]`](/systems/armor-types/). Only the listed countries can draw this type from a lab. The list is checked only when a lab draws its item, as [The draw under Ares rules](/systems/production/#the-draw-under-ares-rules) describes, so a country that later captures a lab can still receive an item drawn for another country. Without Ares rules the key changes nothing.
