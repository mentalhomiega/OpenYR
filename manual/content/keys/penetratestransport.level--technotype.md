---
key: PenetratesTransport.Level
scope: technotype
summary: "Whether a warhead reaches the passengers of a transport."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[CombatDamage]`"
---

`PenetratesTransport.Level` is a Phobos key. The warhead's level must be above 0 and not below the higher of the levels of the transport and of the passenger.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
PenetratesTransport.Level=5
```
