---
key: Degrades
summary: "Whether this country's structures wear down in low power."
see_also: [Degrade.Enabled, MultiplayPassive, "system:low-power-degrade"]
when_omitted:
  kind: computed
  note: "no for a `MultiplayPassive=yes` country, else yes."
---

`Degrades` is an Ares key for a country, and for a house in a campaign map's house section. With [`Degrade.Enabled=yes`](/keys/degrade.enabled/), it decides whether that side's structures wear down while it is short of power, as [low-power structure wear](/systems/low-power-degrade/) describes. A campaign house that does not write it takes its country's setting; multiplayer maps ignore it on houses.

```ini title="rulesmd.ini"
[Americans] ; a country
Degrades=no
```
