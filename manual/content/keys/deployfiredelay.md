---
key: DeployFireDelay
summary: "The frames between two tries of this structure to fire its `DeployFireWeapon`."
see_also: [DeployFire, DeployFireWeapon]
when_omitted:
  kind: value
  value: "14 to 16, drawn at random"
---

`DeployFireDelay` is a Phobos key. A structure with `DeployFire=yes` that is no factory fires at its own cell on the deploy order of its owner. It goes on until it gets another order, or stops after one shot with `FireOnce=yes`.

```ini title="rulesmd.ini"
[GAPOWR]
DeployFireDelay=30
```
