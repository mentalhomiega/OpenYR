---
key: SecretLab.PossibleBoons
summary: The items this tech secret lab may draw under Ares rules, in place of the [General] secret lists.
see_also: [SecretLab, SecretLab.GenerateOnCapture, SecretLab.RequiredHouses, "system:production"]
when_omitted:
  kind: inherited
  note: "[General] SecretInfantry, SecretUnits and SecretBuildings."
---

`SecretLab.PossibleBoons` lists the infantry, vehicle, aircraft and structure types a [`SecretLab=yes`](/keys/secretlab/) structure may offer. It applies when the rules declare [`[ArmorTypes]`](/systems/armor-types/): each draw picks one of the listed types that the lab's new owner cannot already build, as [The draw under Ares rules](/systems/production/#the-draw-under-ares-rules) describes. A name that matches no type is skipped. Without Ares rules the key changes nothing.

```ini title="rulesmd.ini"
[CASLAB] ; example BuildingType
SecretLab.PossibleBoons=SREF,TNKD ; offers a Prism Tank or a Tank Destroyer
```
