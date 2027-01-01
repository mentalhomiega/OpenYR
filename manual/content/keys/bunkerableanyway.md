---
key: BunkerableAnyway
summary: "Whether this vehicle can enter a tank bunker that its other keys keep it out of."
see_also: [Bunkerable]
when_omitted:
  kind: value
  value: "no"
---

`BunkerableAnyway` is a Phobos key. Without the key, a vehicle needs a turret and a weapon to enter, among other things. The key does not override `Bunkerable=no`.

```ini title="rulesmd.ini"
[MTNK]
BunkerableAnyway=yes
```
