---
key: MindControl.ThreatDelay
scope: warheadtype
summary: "The frames in which units do not pick an object that was just mind controlled as their target."
see_also: [MindControl, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[General]`"
---

`MindControl.ThreatDelay` is a Phobos key. A player can still order the attack.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
MindControl.ThreatDelay=90
```
