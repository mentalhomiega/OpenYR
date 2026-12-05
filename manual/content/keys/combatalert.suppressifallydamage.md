---
key: CombatAlert.SuppressIfAllyDamage
summary: "With yes, damage from an allied house raises no combat alert."
when_omitted:
  kind: value
  value: "yes"
---

`CombatAlert.SuppressIfAllyDamage` in `[AudioVisual]` is a Phobos key. It covers damage by a house allied to the damaged object's house, including its own. Damage with no known firer counts as from an enemy.

```ini title="rulesmd.ini"
[AudioVisual]
CombatAlert.SuppressIfAllyDamage=no
```
