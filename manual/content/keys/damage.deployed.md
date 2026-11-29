---
key: Damage.Deployed
summary: "The share of this warhead's damage that a deployed infantryman takes."
see_also: [ProneDamage, Deployer]
when_omitted:
  kind: value
  value: "100%"
---

`Damage.Deployed` multiplies the damage of a hit on an infantryman who is deployed, such as a GI dug in with [`Deployer=yes`](/keys/deployer/). The product is cut to a whole number, but a hit keeps at least one point. A deployed infantryman is never prone, so [`ProneDamage`](/keys/pronedamage/) does not also apply. Forced damage and healing are not changed. An Ares key.

```ini title="rulesmd.ini"
[MYWH] ; a WarheadType
Damage.Deployed=50%
```
