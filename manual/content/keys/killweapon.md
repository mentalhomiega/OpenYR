---
key: KillWeapon
summary: "A weapon that goes off on each object the warhead destroys."
see_also: [KillWeapon.OnFirer, SuppressKillWeapons, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "none"
---

`KillWeapon` is a Phobos key. The firer of the warhead is its firer.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
KillWeapon=DeathBlast
```
