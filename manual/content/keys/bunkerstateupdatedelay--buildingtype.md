---
key: BunkerStateUpdateDelay
scope: buildingtype
summary: "The frames between the steps in which this tank bunker takes in a vehicle or lets it out."
see_also: [Bunker]
when_omitted:
  kind: value
  value: "the value of `BunkerStateUpdateDelay` in `[General]`"
---

`BunkerStateUpdateDelay` is a Phobos key. A lower value closes the bunker sooner.

```ini title="rulesmd.ini"
[NATBNK]
BunkerStateUpdateDelay=5
```
