---
key: Degrades
scope: house-per-scenario
label: 'House low-power wear'
see_also: [Degrade.Enabled, "system:low-power-degrade"]
when_omitted:
  kind: computed
  note: "The country's `Degrades`."
---

```ini title="scenario map file"
[Allied Forces] ; a house section of a campaign map
Degrades=no
```

In a campaign map, this Ares key on a house section decides whether that house's structures wear down in low power, in place of its country's setting. Multiplayer maps ignore it.
