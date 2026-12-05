---
key: SecretLab.ForbiddenHouses
summary: The countries a tech secret lab may not give this type to, under Ares rules.
see_also: [SecretLab, SecretLab.PossibleBoons, "system:production"]
when_omitted:
  kind: inherited
  note: "None."
---

`SecretLab.ForbiddenHouses` lists countries by name, as `RequiredHouses=` does. It applies when the rules declare [`[ArmorTypes]`](/systems/armor-types/). The listed countries cannot draw this type from a lab. The list is checked only when a lab draws its item, as [The draw under Ares rules](/systems/production/#the-draw-under-ares-rules) describes, so a country that later captures a lab can still receive an item drawn for another country. Without Ares rules the key changes nothing.
