---
key: PenetratesTransport.DamageMultiplier
scope: warheadtype
summary: "The multiplier for the damage to passengers."
see_also: [PenetratesTransport.Level, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "1.0"
---

`PenetratesTransport.DamageMultiplier` is a Phobos key. The values of the warhead, of the transport and of the passenger multiply.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
PenetratesTransport.DamageMultiplier=0.5
```
