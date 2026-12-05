---
key: SecretLab.GenerateOnCapture
summary: "With yes, this tech secret lab draws a new item each time a playing country takes it, under Ares rules."
see_also: [SecretLab, SecretLab.PossibleBoons, "system:production"]
when_omitted:
  kind: value
  value: "no"
---

`SecretLab.GenerateOnCapture` applies when the rules declare [`[ArmorTypes]`](/systems/armor-types/). With `yes`, a [`SecretLab=yes`](/keys/secretlab/) structure draws its item again whenever a country that is not `MultiplayPassive=yes` captures it or is given it, so the new owner gets an item it could not build before. With `no`, the lab keeps the item it drew first. [The draw under Ares rules](/systems/production/#the-draw-under-ares-rules) gives the rules. Without Ares rules the key changes nothing.
