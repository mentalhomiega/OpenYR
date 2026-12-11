---
key: StartInMultiplayer.WithConst
summary: "Starts the country with a finished construction yard in place of its base unit."
see_also: [BaseUnit, BuildConst, "system:starting-forces", Bases]
when_omitted:
  kind: value
  value: "no"
---

With `StartInMultiplayer.WithConst=yes`, a match gives the country the first [`BuildConst`](/keys/buildconst/) structure it may own, already built, where its [`BaseUnit`](/keys/baseunit/) would otherwise stand. The structure is laid out as the base unit would deploy from its start position, and when that spot is blocked it goes on the nearest free ground, up to eight cells away. The country gets no base unit. An Ares key.

- **Needs `Bases`.** With [`Bases`](/keys/bases/) off the country gets nothing, as it does without the key.
- **Country with no entry.** A country that may own none of the `BuildConst` structures gets its base unit as usual.
- **Unholy Alliance.** A mode that hands every house all the base units ignores the key.
- **Starting forces.** The budget still counts one unit fewer, as it does for a base unit.
- **Capture the flag.** The flag is attached to a base unit, so a house that starts with a structure carries none.

```ini title="rulesmd.ini"
[Americans] ; a country
StartInMultiplayer.WithConst=yes
```
