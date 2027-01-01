---
key: PowersUp.Owner
summary: "Whose structures this upgrade can be placed on."
see_also: [PowersUp.Buildings]
when_omitted:
  kind: value
  value: "owner"
---

`PowersUp.Owner` is a Phobos key. Takes a list of `owner`, `allies`, `enemies`, `team`, `others` and `all`. An upgrade on the structure of another house belongs to that house.

```ini title="rulesmd.ini"
[MyUpgrade] ; example BuildingType
PowersUp.Owner=owner,allies
```
