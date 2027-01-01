---
key: AISuperWeaponDelay
summary: "The frames between the times at which a computer player looks whether it can fire a superweapon."
see_also: [SW.AITargeting]
when_omitted:
  kind: value
  value: "it looks when it makes its other decisions"
---

`AISuperWeaponDelay` is a Phobos key. With 0 or less, it looks in every frame. The key applies to all kinds of computer player.

```ini title="rulesmd.ini"
[General]
AISuperWeaponDelay=30
```
