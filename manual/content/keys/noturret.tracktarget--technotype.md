---
key: NoTurret.TrackTarget
scope: technotype
summary: "A vehicle without a turret turns to its target while its weapon reloads."
see_also: ["system:weapon-choice"]
when_omitted:
  kind: value
  value: "no"
---

`NoTurret.TrackTarget` is a Phobos key. `[General]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
NoTurret.TrackTarget=yes
```
