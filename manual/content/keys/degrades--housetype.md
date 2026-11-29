---
key: Degrades
scope: housetype
label: 'Country low-power wear'
see_also: [Degrade.Enabled, MultiplayPassive, "system:low-power-degrade"]
when_omitted:
  kind: computed
  note: "no for a `MultiplayPassive=yes` country, else yes."
---

```ini title="rulesmd.ini"
[Americans] ; a country
Degrades=no
```

With [`Degrade.Enabled=yes`](/keys/degrade.enabled/), this Ares key decides whether the country's structures wear down while their house is short of power, as [low-power structure wear](/systems/low-power-degrade/) describes. A house in a campaign map can override it with its own `Degrades`.
