---
key: CreateUnit.SpawnAnim
summary: "Animations played where the unit appears."
when_omitted:
  kind: value
  value: "none"
---

`CreateUnit.SpawnAnim` is a Phobos key. One entry, picked at random with the synced generator when there are several, plays at the unit's location with the owner of the parent animation.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.SpawnAnim=RING1
```
